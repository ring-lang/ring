/* Copyright (c) 2013-2027 Mahmoud Fayed <msfclipper@yahoo.com> */

#include "ring.h"
/* Fast Function Call for Ring VM (Without Eval) */

RING_API void ring_vm_callfuncwithouteval(VM *pVM, const char *cFunc, unsigned int lMethod) {
	unsigned int nCFuncSP, nCFuncParaCount, lEvalCalledFromRingCode, nPC, nTry;
	nPC = pVM->nPC;
	nTry = ring_list_getsize(pVM->pTry);
	nCFuncSP = pVM->nCFuncSP;
	nCFuncParaCount = pVM->nCFuncParaCount;
	lEvalCalledFromRingCode = pVM->lEvalCalledFromRingCode;
	pVM->lEvalCalledFromRingCode = 0;
	/* Load the function and call it */
	ring_vm_loadfunc2(pVM, cFunc, RING_FALSE);
	ring_vm_call2(pVM);
	/* Check calling method from brace */
	if (lMethod) {
		ring_vm_oop_preparecallmethodfrombrace(pVM);
	}
	/* Execute the function */
	do {
		ring_vm_fetch(pVM);
		/* If we have active Catch block then continue in the main loop */
		if ((ring_list_getsize(pVM->pTry) < nTry) || (pVM->nPC == nPC)) {
			break;
		}
	} while (pVM->nPC <= RING_VM_INSTRUCTIONSCOUNT);
	/*
	**  Prepare the function output as a value
	**  Don't return a value if we have active Catch block
	*/
	if (ring_list_getsize(pVM->pTry) >= nTry) {
		ring_vm_pushv(pVM);
	}
	pVM->nCFuncSP = nCFuncSP;
	pVM->nCFuncParaCount = nCFuncParaCount;
	pVM->lEvalCalledFromRingCode = lEvalCalledFromRingCode;
}
/* Fast Function Call for Extensions (Without Eval) */

RING_API void ring_vm_callfunction(VM *pVM, char *cFuncName) {
	unsigned int nCurrentFuncCall;
	/* Lower Case and pass () in the end */
	ring_general_lower(cFuncName);
	/* Prepare (Remove effects of the current function) */
	nCurrentFuncCall = pVM->nCurrentFuncCall;
	RING_VM_DELETELASTFUNCCALL;
	/* Load the function and call it */
	ring_vm_loadfunc2(pVM, cFuncName, RING_FALSE);
	ring_vm_call2(pVM);
	/* Execute the function */
	ring_vm_mainloopforeval(pVM);
	/* Free Stack */
	ring_vm_freestack(pVM);
	pVM->nCurrentFuncCall = nCurrentFuncCall;
	/* Avoid normal steps after this function, because we deleted the scope in Prepare */
	pVM->lActiveCatch = 1;
}
/* Execute Code for Extensions (Using Eval) */

RING_API void ring_vm_runcode(VM *pVM, const char *cStr) {
	unsigned int nEvalReturnPC, lEvalReallocationFlag, nPC, nRunVM, nSP, nFuncSP, nCFuncSP, nCFuncParaCount,
	    nLineNumber;
	/* Save state to take in mind nested events execution */
	pVM->nRunCode++;
	nEvalReturnPC = pVM->nEvalReturnPC;
	lEvalReallocationFlag = pVM->lEvalReallocationFlag;
	nPC = pVM->nPC;
	nSP = pVM->nSP;
	nFuncSP = pVM->nFuncSP;
	nCFuncSP = pVM->nCFuncSP;
	nCFuncParaCount = pVM->nCFuncParaCount;
	nLineNumber = RING_VM_IR_GETLINENUMBER;
	ring_vm_mutexlock(pVM);
	pVM->lEvalCalledFromRingCode = 1;
	/* Take in mind nested events */
	if (pVM->nRunCode != 1) {
		pVM->lRetEvalDontDelete = 1;
	}
	nRunVM = ring_vm_eval(pVM, cStr);
	pVM->lEvalCalledFromRingCode = 0;
	ring_vm_mutexunlock(pVM);
	if (nRunVM) {
		ring_vm_mainloopforeval(pVM);
	}
	/* Restore state to take in mind nested events execution */
	pVM->nRunCode--;
	pVM->nEvalReturnPC = nEvalReturnPC;
	pVM->lEvalReallocationFlag = lEvalReallocationFlag;
	pVM->nPC = nPC;
	/* Restore Stack to avoid Stack Overflow */
	pVM->nSP = nSP;
	pVM->nFuncSP = nFuncSP;
	pVM->nCFuncSP = nCFuncSP;
	pVM->nCFuncParaCount = nCFuncParaCount;
	RING_VM_IR_SETLINENUMBER(nLineNumber);
}
/* Eval Functions */

int ring_vm_eval(VM *pVM, const char *cStr) {
	unsigned int nPC, nCont, nLastPC, nRunVM, x, nSize, nMark, nIns, lUpdate, nFunctions, nClasses, nPackages,
	    nFiles;
	unsigned int aPara[2];
	Scanner *pScanner;
	List *pIR, *pList, *pSizes;
	nSize = strlen(cStr);
	if (nSize == 0) {
		return RING_FALSE;
	}
	nPC = pVM->nPC;
	nFiles = ring_list_getsize(pVM->pRingState->pRingFilesList);
	/* Add virtual file name */
	ring_list_addstring_gc(pVM->pRingState, pVM->pRingState->pRingFilesList, RING_CSTR_EVAL);
	ring_list_addstring_gc(pVM->pRingState, pVM->pRingState->pRingFilesStack, RING_CSTR_EVAL);
	pScanner = ring_scanner_new(pVM->pRingState);
	for (x = 0; x < nSize; x++) {
		ring_scanner_readchar(pScanner, cStr[x]);
	}
	nCont = ring_scanner_checklasttoken(pScanner);
	/* Add Token "End of Line" to the end of any program */
	ring_scanner_endofline(pScanner);
	nLastPC = RING_VM_INSTRUCTIONSCOUNT;
	nRunVM = 0;
	/* Get Functions/Classes Size before change by parser */
	aPara[0] = nLastPC;
	aPara[1] = ring_list_getsize(pVM->pFunctionsMap) + ring_list_getsize(pVM->pClassesMap) +
		   ring_list_getsize(pVM->pPackagesMap) + ring_list_getsize(pVM->pPCBlockFlag);
	nFunctions = ring_list_getsize(pVM->pFunctionsMap);
	nClasses = ring_list_getsize(pVM->pClassesMap);
	nPackages = ring_list_getsize(pVM->pPackagesMap);
	/*
	**  Call Parser
	**  The new code could add classes to packages that already exist
	*/
	pSizes = ring_list_new_gc(pVM->pRingState, RING_ZERO);
	for (x = 1; x <= nPackages; x++) {
		pList = ring_list_getlist(pVM->pPackagesMap, x);
		pList = ring_list_getlist(pList, RING_PACKAGES_CLASSESLIST);
		ring_list_addint_gc(pVM->pRingState, pSizes, ring_list_getsize(pList));
	}
	if (nCont == 1) {
		pVM->pRingState->lNoLineNumber = 1;
		nRunVM = ring_parser_start(pVM->pRingState, pScanner->pTokens);
		pVM->pRingState->lNoLineNumber = 0;
	}
	/* Prepare the ByteCode */
	if (nRunVM == 1) {
		/*
		**  Generate Code
		**  Generate  Hash Table
		*/
		ring_vm_custmutexlock(pVM, pVM->aCustomMutex[RING_VM_CUSTOMMUTEX_FUNCHASHTABLE]);
		ring_list_genhashtable2_gc(pVM->pRingState, pVM->pFunctionsMap);
		ring_vm_custmutexunlock(pVM, pVM->aCustomMutex[RING_VM_CUSTOMMUTEX_FUNCHASHTABLE]);
		if (pVM->lEvalCalledFromRingCode) {
			ring_scanner_addreturn3(pVM->pRingState, aPara);
		} else {
			ring_scanner_addreturn2(pVM->pRingState);
		}
		ring_vm_blockflag2(pVM, nPC);
		pVM->pRingState->nInstructionsCount += ring_list_getsize(pVM->pRingState->pRingGenCode);
		pVM->nPC = nLastPC + 1;
		if (RING_VM_INSTRUCTIONSCOUNT > pVM->nEvalReallocationSize) {
			pVM->pByteCode =
			    (ByteCode *)ring_realloc(pVM->pByteCode, sizeof(ByteCode) * RING_VM_INSTRUCTIONSCOUNT);
			if (pVM->lEvalCalledFromRingCode) {
				/* Here eval() function is called from .ring files ( not by the VM for
				 * setter/getter/operator overloadi */
				pVM->lEvalReallocationFlag = 1;
			}
			/* Update the Eval Reallocation Size after Reallocation */
			pVM->nEvalReallocationSize = RING_VM_INSTRUCTIONSCOUNT;
		} else {
			pVM->lEvalReallocationFlag = 0;
		}
		/* Load New Code */
		nMark = pVM->pRingState->nInstructionsCount;
		lUpdate = pVM->lEvalCalledFromRingCode;
		pVM->pRingState->nInstructionsCount -= ring_list_getsize(pVM->pRingState->pRingGenCode);
		for (x = 1; x <= RING_VM_INSTRUCTIONSLISTSIZE; x++) {
			/* Let Return commands Jump to Return From Eval command */
			if (lUpdate) {
				pIR = ring_list_getlist(pVM->pCode, x);
				nIns = ring_list_getint(pIR, RING_PARSER_ICG_OPERATIONCODE);
				if (nIns == ICO_RETURN) {
					ring_list_setint_gc(pVM->pRingState, pIR, RING_PARSER_ICG_OPERATIONCODE,
							    ICO_JUMP);
					ring_list_addint_gc(pVM->pRingState, pIR, nMark);
				} else if (nIns == ICO_RETNULL) {
					ring_list_setint_gc(pVM->pRingState, pIR, RING_PARSER_ICG_OPERATIONCODE,
							    ICO_PUSHNULLTHENJUMP);
					ring_list_addint_gc(pVM->pRingState, pIR, nMark);
				} else if (nIns == ICO_RETURNN) {
					ring_list_setint_gc(pVM->pRingState, pIR, RING_PARSER_ICG_OPERATIONCODE,
							    ICO_PUSHNTHENJUMP);
					ring_list_addint_gc(pVM->pRingState, pIR, nMark);
				} else if ((nIns == ICO_NEWFUNC) || (nIns == ICO_NEWCLASS)) {
					lUpdate = 0;
				}
			}
			ring_vm_tobytecode(pVM, x);
		}
		pVM->pRingState->nInstructionsCount += ring_list_getsize(pVM->pRingState->pRingGenCode);
		/*
		**  The mainloop will be called again
		**  We do this to execute eval instructions directly
		**  This is necessary when we have GUI library that takes the event loop
		**  Then an event uses the eval() function to execute instructions
		**  We don't call the main loop here we call it from ring_vm_call()
		**  We do this to execute the eval() instructions in the correct scope
		**  Because when we call a C Function like eval() we have parameters scope
		**  Before we call the main loop from ring_vm_call the parameters scope will be deleted
		**  And the local scope will be restored so we can use it from eval()
		*/
	}
	/* Clean Memory */
	if ((nCont == 1) && (nRunVM == 0)) {
		ring_vm_backstate(pVM, pVM->pFunctionsMap, nFunctions);
		ring_vm_backstate(pVM, pVM->pClassesMap, nClasses);
		ring_vm_backstate(pVM, pVM->pPackagesMap, nPackages);
		for (x = 1; x <= nPackages; x++) {
			pList = ring_list_getlist(pVM->pPackagesMap, x);
			pList = ring_list_getlist(pList, RING_PACKAGES_CLASSESLIST);
			ring_vm_backstate(pVM, pList, ring_list_getint(pSizes, x));
		}
		/* The files loaded by the failed code could be loaded again */
		ring_vm_backstate(pVM, pVM->pRingState->pRingFilesList, nFiles + 1);
	}
	ring_list_delete_gc(pVM->pRingState, pSizes);
	ring_scanner_delete(pScanner);
	/*
	**  Since we may have a Syntax Error, We must delete the generated code
	**  Without doing this, RingREPL will suffer from many problems after having a Syntax Error
	**  Like executing (Old Code) when writing new code after having a Syntax Error
	*/
	ring_list_deleteallitems_gc(pVM->pRingState, pVM->pRingState->pRingGenCode);
	ring_list_deletelastitem_gc(pVM->pRingState, pVM->pRingState->pRingFilesList);
	ring_list_deletelastitem_gc(pVM->pRingState, pVM->pRingState->pRingFilesStack);
	/* Check Error */
	if ((nCont == 0) || (nRunVM == 0)) {
		ring_vm_error(pVM, RING_VM_ERROR_EVAL);
	}
	return nRunVM;
}

void ring_vm_returneval(VM *pVM) {
	unsigned int aPara[2];
	/*
	**  This function will always be called after each eval() execution
	**  We replace the instruction with ICO_RETURN to avoid executing it in nested Eval
	*/
	RING_VM_IR_OPCODE = ICO_RETURN;
	ring_vm_return(pVM);
	ring_vm_mutexlock(pVM);
	aPara[0] = RING_VM_IR_READIVALUE(RING_VM_IR_REG1);
	aPara[1] = RING_VM_IR_READIVALUE(RING_VM_IR_REG2);
	if (aPara[1] == ring_list_getsize(pVM->pFunctionsMap) + ring_list_getsize(pVM->pClassesMap) +
			    ring_list_getsize(pVM->pPackagesMap) + ring_list_getsize(pVM->pPCBlockFlag)) {
		/*
		**  The code interpreted by eval doesn't add new functions or new classes or load new files
		**  This means that the code can be deleted without any problems
		**  We do that to avoid memory leaks
		*/
		ring_vm_cleanevalcode(pVM, aPara[0]);
	}
	/*
	**  nEvalReturnPC is checked by the ring_vm_mainloop to end the loop
	**  if the pVM->nPC becomes <= pVM->nEvalReturnPC the loop will be terminated
	**  Remember that this is just a sub loop (another main loop) created after using eval()
	**  If we don't terminate the sub main loop , this is just an extra overhead
	**  Also terminating the sub main loop is a must when we do GUI programming
	**  Because in GUI programming, the main loop calls the GUI Main Loop
	**  During GUI main loop when event happens that calls a ring code
	**  Eval will be used and a sub main loop will be executed
	**  If we don't terminate the sub main loop, we can't return to the GUI Main Loop
	**  It's necessary to return to the GUI main loop
	**  When the GUI Main Loop Ends, we return to the Ring Main Loop
	*/
	pVM->nEvalReturnPC = aPara[0];
	ring_vm_mutexunlock(pVM);
}

void ring_vm_mainloopforeval(VM *pVM) {
	unsigned int nDontDelete, nType, nOut, nSP, nFuncSP, nCFuncSP, nCFuncParaCount, nInClassRegion, nInsideEval,
	    nStartPC, nEvalSP, lCatchErrorOutsideEval;
	double nNumber;
	String *pString;
	void *pPointer, *pAssignment;
	/* Check many nested Eval */
	if (pVM->nInsideEval == RING_VM_MAXNESTEDEVAL) {
		ring_vm_error(pVM, RING_VM_ERROR_MAXNESTEDEVAL);
		return;
	}
	pVM->pRingState->lStartPoolManager = 1;
	pVM->nInsideEval++;
	nDontDelete = pVM->lRetEvalDontDelete;
	pVM->lRetEvalDontDelete = 0;
	/* Save Stack */
	nSP = pVM->nSP;
	nFuncSP = pVM->nFuncSP;
	nCFuncSP = pVM->nCFuncSP;
	nCFuncParaCount = pVM->nCFuncParaCount;
	nEvalSP = pVM->nEvalSP;
	pVM->nEvalSP = nSP;
	pAssignment = pVM->pAssignment;
	nInClassRegion = pVM->nInClassRegion;
	nInsideEval = pVM->nInsideEval;
	nStartPC = pVM->nPC;
	/* Allows showing the OPCODE */
	if (pVM->pRingState->lPrintInstruction) {
		do {
			ring_vm_fetch2(pVM);
			if (pVM->nPC <= pVM->nEvalReturnPC) {
				pVM->nEvalReturnPC = 0;
				break;
			}
			if (pVM->nInsideEval != nInsideEval) {
				ring_vm_cleanevalcode(pVM, nStartPC - 1);
				break;
			}
		} while (pVM->nPC <= RING_VM_INSTRUCTIONSCOUNT);
	} else {
		do {
			ring_vm_fetch(pVM);
			if (pVM->nPC <= pVM->nEvalReturnPC) {
				pVM->nEvalReturnPC = 0;
				break;
			}
			if (pVM->nInsideEval != nInsideEval) {
				ring_vm_cleanevalcode(pVM, nStartPC - 1);
				break;
			}
		} while (pVM->nPC <= RING_VM_INSTRUCTIONSCOUNT);
	}
	lCatchErrorOutsideEval = pVM->nInsideEval != nInsideEval;
	if (pVM->nInsideEval == nInsideEval) {
		pVM->nInsideEval--;
	}
	pVM->lRetEvalDontDelete = nDontDelete;
	/* Save Output */
	nOut = RING_EVALOUTPUT_NULL;
	if (!lCatchErrorOutsideEval && (pVM->nSP > nSP)) {
		if (RING_VM_STACK_ISNUMBER) {
			nOut = RING_EVALOUTPUT_NUMBER;
			nNumber = RING_VM_STACK_READN;
		} else if (RING_VM_STACK_ISSTRING) {
			nOut = RING_EVALOUTPUT_STRING;
			pString = ring_string_new2_gc(pVM->pRingState, RING_VM_STACK_READC, RING_VM_STACK_STRINGSIZE);
		} else if (RING_VM_STACK_ISPOINTER) {
			nOut = RING_EVALOUTPUT_POINTER;
			pPointer = RING_VM_STACK_READP;
			nType = RING_VM_STACK_OBJTYPE;
			if (nType == RING_OBJTYPE_VARIABLE) {
				if (ring_vm_checknull(pVM, RING_CHECKNULL_NOERROR)) {
					nOut = RING_EVALOUTPUT_NULL;
				}
			}
		}
	}
	/* Restore Stack */
	pVM->nSP = nSP;
	pVM->nFuncSP = nFuncSP;
	pVM->nCFuncSP = nCFuncSP;
	pVM->nCFuncParaCount = nCFuncParaCount;
	pVM->nEvalSP = nEvalSP;
	pVM->pAssignment = pAssignment;
	/* When an error is caught outside eval(), catch already restored the class region counter */
	if (!lCatchErrorOutsideEval) {
		pVM->nInClassRegion = nInClassRegion;
	}
	/* Push Output */
	if (nOut == RING_EVALOUTPUT_NUMBER) {
		RING_VM_STACK_PUSHNVALUE(nNumber);
	} else if (nOut == RING_EVALOUTPUT_STRING) {
		RING_VM_STACK_PUSHCVALUE2(ring_string_get(pString), ring_string_size(pString));
		ring_string_delete_gc(pVM->pRingState, pString);
	} else if (nOut == RING_EVALOUTPUT_POINTER) {
		RING_VM_STACK_PUSHPVALUE(pPointer);
		RING_VM_STACK_OBJTYPE = nType;
	}
}

void ring_vm_cleanevalcode(VM *pVM, unsigned int nCodeSize) {
	if (pVM->lRetEvalDontDelete || (RING_VM_INSTRUCTIONSCOUNT <= nCodeSize)) {
		return;
	}
	while (RING_VM_INSTRUCTIONSCOUNT > nCodeSize) {
		RING_VM_DELETELASTINSTRUCTION;
	}
	if (pVM->lEvalReallocationFlag == RING_TRUE) {
		pVM->lEvalReallocationFlag = RING_FALSE;
		pVM->pByteCode = (ByteCode *)ring_realloc(pVM->pByteCode, sizeof(ByteCode) * RING_VM_INSTRUCTIONSCOUNT);
		/* Update the Eval Reallocation Size after Reallocation */
		pVM->nEvalReallocationSize = RING_VM_INSTRUCTIONSCOUNT;
	}
}

void ring_vm_useextrabytecode(VM *pVM) {
	unsigned int x;
	/* Prepare the Jump */
	ring_vm_blockflag2(pVM, pVM->nPC);
	pVM->nPC = RING_VM_INSTRUCTIONSCOUNT + 1;
	/* Increase the instructions count */
	pVM->pRingState->nInstructionsCount += ring_list_getsize(pVM->pRingState->pRingGenCode);
	/* Check the need for memory reallocation */
	if (RING_VM_INSTRUCTIONSCOUNT > pVM->nEvalReallocationSize) {
		pVM->pByteCode = (ByteCode *)ring_realloc(pVM->pByteCode, sizeof(ByteCode) * RING_VM_INSTRUCTIONSCOUNT);
		pVM->nEvalReallocationSize = RING_VM_INSTRUCTIONSCOUNT;
	}
	/* Add the byte code */
	pVM->pRingState->nInstructionsCount -= ring_list_getsize(pVM->pRingState->pRingGenCode);
	for (x = 1; x <= RING_VM_INSTRUCTIONSLISTSIZE; x++) {
		ring_vm_tobytecode(pVM, x);
	}
	pVM->pRingState->nInstructionsCount += ring_list_getsize(pVM->pRingState->pRingGenCode);
	/* Clean memory */
	ring_list_deleteallitems_gc(pVM->pRingState, pVM->pRingState->pRingGenCode);
	/* Prevent deleting the new instructions if we are inside Eval() */
	if (pVM->nInsideEval) {
		pVM->lRetEvalDontDelete = RING_TRUE;
	}
}
