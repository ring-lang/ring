/* Copyright (c) 2013-2027 Mahmoud Fayed <msfclipper@yahoo.com> */

#include "ring.h"

RING_API void ring_vm_error(VM *pVM, const char *cStr) {
	/* Check if we have active error */
	if ((pVM->lActiveError) || (pVM->lInsideCFunc && pVM->lActiveCatch)) {
		return;
	}
	pVM->lActiveError = RING_TRUE;
	/* Set Error Variable */
	RING_VAR_SETSTRING_GC(pVM->pRingState, pVM->pErrorMsg, cStr);
	/* Check BraceError() */
	if (pVM->lCheckBraceError && (pVM->nCurrentObjState > 0) && (RING_VM_LASTOBJSTATE != NULL)) {
		fflush(stdout);
		pVM->lActiveError = RING_FALSE;
		if (ring_vm_oop_internalcallforbracemethod(pVM, RING_CSTR_BRACEERROR)) {
			return;
		}
		pVM->lActiveError = RING_TRUE;
	}
	pVM->lCheckBraceError = RING_TRUE;
	if (ring_list_getsize(pVM->pTry) == RING_ZERO) {
		/* An error inside ringvm_errorhandler() doesn't call it again */
		if ((!pVM->lInErrorHandler) &&
		    ring_list_findstring_gc(pVM->pRingState, pVM->pFunctionsMap, RING_CSTR_RINGVMERRORHANDLER,
					    RING_FUNCMAP_NAME)) {
			pVM->lInErrorHandler = RING_TRUE;
			pVM->lActiveError = RING_FALSE;
			ring_vm_callfuncwithouteval(pVM, RING_CSTR_RINGVMERRORHANDLER, RING_FALSE);
			pVM->lActiveError = RING_TRUE;
			pVM->lInErrorHandler = RING_FALSE;
			if (pVM->lPassError == RING_TRUE) {
				pVM->lPassError = RING_FALSE;
				if (strcmp(cStr, RING_VM_ERROR_STACKOVERFLOW) != 0) {
					return;
				}
			}
		}
		if (pVM->lHideErrorMsg == RING_FALSE) {
			ring_vm_showerrormessage(pVM, cStr);
		}
		/* Trace */
		pVM->lActiveError = RING_FALSE;
		RING_VM_TRACEEVENT(RING_VM_TRACEEVENT_ERROR);
		if ((pVM->lPassError == RING_TRUE) && (!pVM->lInErrorHandler) &&
		    (strcmp(cStr, RING_VM_ERROR_STACKOVERFLOW) != 0)) {
			pVM->lPassError = RING_FALSE;
			return;
		}
		pVM->lActiveError = RING_TRUE;
		ring_vm_shutdown(pVM, RING_EXIT_FAIL);
		return;
	}
	/*
	**  Check Eval In Scope
	**  When we have ringvm_evalinscope() We don't support try/catch
	**  We just display the error message and continue
	*/
	if (pVM->nEvalInScope) {
		ring_vm_showerrormessage(pVM, cStr);
		pVM->lActiveError = RING_FALSE;
		ring_vm_freestack(pVM);
		return;
	}
	ring_vm_catch(pVM, cStr);
	pVM->lActiveError = RING_FALSE;
}

void ring_vm_error2(VM *pVM, const char *cStr, const char *cStr2) {
	String *pError;
	pError = RING_VAR_GETSTRINGOBJ(pVM->pErrorMsg);
	ring_string_set_gc(pVM->pRingState, pError, cStr);
	ring_string_add_gc(pVM->pRingState, pError, ": ");
	ring_string_add_gc(pVM->pRingState, pError, cStr2);
	ring_vm_error(pVM, ring_string_get(pError));
}

RING_API void ring_vm_shutdown(VM *pVM, int nExitCode) {
	if (pVM->pRingState->nRingInsideRing == 0) {
		ring_state_exit(pVM->pRingState, nExitCode);
	} else {
		ring_vm_bye(pVM);
	}
}

RING_API void ring_vm_showerrormessage(VM *pVM, const char *cStr) {
	int x, lFunctionCall, nRecursion, nPos;
	char *cStr2, *cStr3;
	const char *cFile, *cFile2;
	const char *cOldFile;
	FuncCall *pFuncCall, *pFuncCall2;
	/* CGI Support */
	ring_state_cgiheader(pVM->pRingState);
	/* Print the Error Message */
	printf("\nLine %d %s \n", RING_VM_IR_GETLINENUMBER, cStr);
	/* Print Calling Information */
	cOldFile = NULL;
	lFunctionCall = 0;
	nRecursion = 0;
	for (x = RING_VM_FUNCCALLSCOUNT; x >= 1; x--) {
		pFuncCall = RING_VM_GETFUNCCALL(x);
		/*
		**  If we have ICO_LOADFUNC but not ICO_CALL then we need to pass
		**  ICO_LOADFUNC is executed, but still ICO_CALL is not executed!
		*/
		if (pFuncCall->nCallerPC == 0) {
			cOldFile = (const char *)pFuncCall->cFileName;
			continue;
		}
		if (pFuncCall->nType == RING_FUNCTYPE_SCRIPT) {
			cStr2 = (char *)pFuncCall->cName;
			if (strcmp(cStr2, RING_CSTR_EMPTY) == 0) {
				break;
			}
			/* Don't repeat messages in case of recursion */
			if (x != 1) {
				nPos = x - 1;
				pFuncCall2 = RING_VM_GETFUNCCALL(x - 1);
				while (pFuncCall2->nType != RING_FUNCTYPE_SCRIPT) {
					nPos--;
					if (nPos > 0) {
						pFuncCall2 = RING_VM_GETFUNCCALL(nPos);
					} else {
						break;
					}
				}
				if (pFuncCall->nStatus == pFuncCall2->nStatus) {
					cStr3 = (char *)pFuncCall2->cName;
					cFile = (const char *)pFuncCall->cNewFileName;
					cFile2 = (const char *)pFuncCall2->cNewFileName;
					if ((cFile == cFile2) && (strcmp(cStr2, cStr3) == 0)) {
						nRecursion++;
						continue;
					}
				}
			}
			/*
			**  Prepare Message
			**  In
			*/
			printf("In ");
			/* Method or Function */
			if (pFuncCall->lMethod) {
				printf("method ");
			} else {
				printf("function ");
			}
			/* Function Name */
			printf("%s", cStr2);
			/* Adding () */
			printf("() in file ");
			/* File Name */
			if (pVM->nInClassRegion) {
				cFile = pVM->cFileNameInClassRegion;
			} else {
				cFile = (const char *)pFuncCall->cNewFileName;
			}
			printf("%s", cFile);
			/* Called From */
			printf("\n\nCalled from line %d ", pFuncCall->nLineNumber);
			lFunctionCall = 1;
		} else {
			printf("In %s() ", pFuncCall->cName);
		}
	}
	if (lFunctionCall) {
		printf("in file %s ", ring_list_getstring(pVM->pRingState->pRingFilesList, RING_ONE));
	} else {
		if (pVM->nInClassRegion) {
			cFile = pVM->cFileNameInClassRegion;
		} else {
			if (cOldFile == NULL) {
				cFile = pVM->cFileName;
			} else {
				cFile = cOldFile;
			}
		}
		printf("in file %s ", cFile);
	}
	if (nRecursion != 0) {
		printf("\n---{ Recursion Depth: %d }---\n", nRecursion);
	}
	fflush(stdout);
}

void ring_vm_setfilename(VM *pVM) {
	if (pVM->nInClassRegion) {
		/*
		**  We are using special attribute for this region to avoid save/restore file name
		**  If we used pVM->cFileName we could get problem in finding classes and packages
		*/
		pVM->cFileNameInClassRegion = RING_VM_IR_READC;
		return;
	}
	pVM->cPrevFileName = pVM->cFileName;
	pVM->cFileName = RING_VM_IR_READC;
}

void ring_vm_traceevent(VM *pVM, char nEvent) {
	FuncCall *pFuncCall;
	List *pTry;
	unsigned int lActiveCatch;
	if ((pVM->lTrace == 1) && (pVM->lTraceActive == 0)) {
		pVM->lTraceActive = 1;
		pVM->nTraceEvent = nEvent;
		/* Prepare Trace Data */
		ring_list_deleteallitems_gc(pVM->pRingState, pVM->pTraceData);
		/* Add Line Number */
		ring_list_adddouble_gc(pVM->pRingState, pVM->pTraceData, RING_VM_IR_GETLINENUMBER);
		/* Add File Name */
		ring_list_addstring_gc(pVM->pRingState, pVM->pTraceData, pVM->cFileName);
		/* Add Function/Method Name */
		if (RING_VM_FUNCCALLSCOUNT > 0) {
			pFuncCall = RING_VM_LASTFUNCCALL;
			ring_list_addstring_gc(pVM->pRingState, pVM->pTraceData, pFuncCall->cName);
			/* Method or Function */
			ring_list_adddouble_gc(pVM->pRingState, pVM->pTraceData, pFuncCall->lMethod);
		} else {
			ring_list_addstring_gc(pVM->pRingState, pVM->pTraceData, RING_CSTR_EMPTY);
			/* Method or Function */
			ring_list_adddouble_gc(pVM->pRingState, pVM->pTraceData, RING_NOVALUE);
		}
		/*
		**  Execute Trace Function
		**  The trace function runs in a nested loop, so the try/catch of the traced code can't catch its
		**  errors, and its own try/catch must not change the state of the traced code
		*/
		pTry = pVM->pTry;
		lActiveCatch = pVM->lActiveCatch;
		pVM->pTry = ring_list_new_gc(pVM->pRingState, RING_ZERO);
		ring_vm_runcode(pVM, ring_string_get(pVM->pTrace));
		ring_list_delete_gc(pVM->pRingState, pVM->pTry);
		pVM->pTry = pTry;
		pVM->lActiveCatch = lActiveCatch;
		pVM->lTraceActive = 0;
		pVM->nTraceEvent = 0;
	}
}
