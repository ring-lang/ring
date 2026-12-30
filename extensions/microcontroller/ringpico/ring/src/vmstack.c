/* Copyright (c) 2013-2026 Mahmoud Fayed <msfclipper@yahoo.com> */

#include "ring.h"

void ring_vm_pushv(VM *pVM) {
	if (pVM->nSP <= pVM->nFuncSP) {
		/*
		**  Happens after using EVAL() in this case we avoid PUSHV
		**  Add Output Value (if Eval() parameter (Code to be executed) miss the Return <Expr> command)
		*/
		RING_VM_STACK_PUSHCVALUE(RING_CSTR_EMPTY);
		return;
	}
	if (!RING_VM_STACK_ISPOINTER) {
		return;
	}
	switch (RING_VM_STACK_OBJTYPE) {
	case RING_OBJTYPE_VARIABLE:
		if (!ring_vm_checknull(pVM, RING_CHECKNULL_SHOWERROR)) {
			ring_vm_varpushv(pVM);
		}
		break;
	case RING_OBJTYPE_LISTITEM:
		ring_vm_listpushv(pVM);
		break;
	case RING_OBJTYPE_SUBSTRING:
		ring_vm_stringpushv(pVM);
		break;
	}
}

unsigned int ring_vm_checknull(VM *pVM, int lShowError) {
	List *pVar;
	String *pString;
	pVar = (List *)RING_VM_STACK_READP;
	/* Check NULL Value */
	if ((pVM->nInClassRegion == 0) && (RING_VAR_GETTYPE(pVar) == RING_VM_NULL) && (RING_VAR_ISSTRING(pVar))) {
		if (strcmp(RING_VAR_GETSTRING(pVar), RING_CSTR_NULL) == 0) {
			if (lShowError) {
				/*
				**  We create pString because ring_vm_error2() could interact with Try/Catch and change
				*the State
				**  So we check pVM->pActiveMem before calling ring_vm_error2() function
				*/
				pString = ring_string_new2_gc(pVM->pRingState, RING_VAR_GETNAME(pVar),
							      RING_VAR_GETNAMESIZE(pVar));
				if (ring_list_islist(pVM->pActiveMem, ring_list_getsize(pVM->pActiveMem))) {
					if (ring_list_getlist(pVM->pActiveMem, ring_list_getsize(pVM->pActiveMem)) ==
					    pVar) {
						ring_vm_custmutexlock(
						    pVM, pVM->aCustomMutex[RING_VM_CUSTOMMUTEX_VARHASHTABLE]);
						/* Delete the Item from the HashTable */
						if (ring_list_gethashtable(pVM->pActiveMem) != NULL) {
							ring_hashtable_deleteitem_gc(
							    pVM->pRingState, ring_list_gethashtable(pVM->pActiveMem),
							    RING_VAR_GETNAME(pVar));
						}
						/* Delete the variable from the active scope */
						ring_list_deletelastitem_gc(pVM->pRingState, pVM->pActiveMem);
						ring_vm_custmutexunlock(
						    pVM, pVM->aCustomMutex[RING_VM_CUSTOMMUTEX_VARHASHTABLE]);
						/* We deleted the variable, so we remove it from the Stack to avoid
						 * usage after delete */
						RING_VM_STACK_POP;
						/* We replace it with NULL */
						RING_VM_STACK_PUSHCVALUE(RING_CSTR_EMPTY);
					}
				}
				ring_vm_error2(pVM, RING_VM_ERROR_USINGNULLVARIABLE, ring_string_get(pString));
				ring_string_delete_gc(pVM->pRingState, pString);
			}
			return RING_TRUE;
		}
	}
	return RING_FALSE;
}

void ring_vm_varpushv(VM *pVM) {
	List *pVar, *pList;
	pVar = (List *)RING_VM_STACK_READP;
	/* We don't use POP, because PUSHCVAR and PUSHNVAR don't do SP++ */
	switch (RING_VAR_VALUETYPE(pVar)) {
	case ITEMTYPE_NUMBER:
		RING_VM_STACK_PUSHNVAR;
		break;
	case ITEMTYPE_STRING:
		if (!ring_vm_lendstring(pVM, pVar)) {
			RING_VM_STACK_PUSHCVAR;
		}
		break;
	case ITEMTYPE_LIST:
		/* Support using { } to access object after object name */
		pList = RING_VAR_GETLIST(pVar);
		ring_vm_oop_setbraceobj(pVM, pList);
		break;
	}
}

void ring_vm_loadaddress(VM *pVM) {
	unsigned int x, lFound;
	lFound = ring_vm_findvar(pVM, RING_VM_IR_READC);
	if (lFound == 0) {
		ring_vm_newvar(pVM, RING_VM_IR_READC);
		/* Support for private attributes */
		ring_vm_setvarprivateflag(pVM, (List *)RING_VM_STACK_READP, pVM->lPrivateFlag);
	}
	/* Don't change instruction if it's LoadAFirst */
	if ((pVM->lFirstAddress == 1) || (lFound == 0) ||
	    ((RING_VM_STACK_OBJTYPE == RING_OBJTYPE_VARIABLE) && ring_vm_checknull(pVM, RING_CHECKNULL_NOERROR))) {
		return;
	}
	if (pVM->nVarScope == RING_VARSCOPE_GLOBAL) {
		if (strcmp(RING_VM_IR_READC, RING_CSTR_THIS) != 0) {
			/* Replace LoadAddress with PUSHP for better performance */
			RING_VM_IR_OPCODE = ICO_PUSHP;
			RING_VM_IR_ITEMSETPOINTER(RING_VM_IR_ITEM(RING_VM_IR_REG2), RING_VM_STACK_READP);
			RING_VM_IR_SETINTREG(pVM->nActiveScopeID);
			RING_VM_IR_SETREG2TYPE(RING_VM_REGTYPE_POINTER);
			/* Check if we have ICO_PUSHV */
			RING_VM_IR_SETFLAGREG2(RING_VM_IR_OPCODEVALUE(pVM->nPC - 1) == ICO_PUSHV);
		}
	} else if (pVM->nVarScope == RING_VARSCOPE_LOCAL) {
		if (ring_vm_isinsideloop(pVM)) {
			/* Replace LoadAddress with PUSHPLOCAL for better performance */
			RING_VM_IR_OPCODE = ICO_PUSHPLOCAL;
			RING_VM_IR_ITEMSETPOINTER(RING_VM_IR_ITEM(RING_VM_IR_REG2), RING_VM_STACK_READP);
			RING_VM_IR_SETINTREG(pVM->nActiveScopeID);
			RING_VM_IR_SETREG2TYPE(RING_VM_REGTYPE_POINTER);
			/* Check if we have ICO_PUSHV */
			RING_VM_IR_SETFLAGREG2(RING_VM_IR_OPCODEVALUE(pVM->nPC - 1) == ICO_PUSHV);
		} else if (!RING_VM_IR_GETFLAGREG) {
			RING_VM_IR_SETFLAGREG(RING_TRUE);
			/* Check if we can use ICO_PUSHARG */
			for (x = 1; x <= ring_vm_funccallparacount(pVM); x++) {
				if (x <= ring_list_getsize(pVM->pActiveMem) && ring_list_islist(pVM->pActiveMem, x)) {
					if (ring_list_getlist(pVM->pActiveMem, x) == RING_VM_STACK_READP) {
						RING_VM_IR_OPCODE = ICO_PUSHARG;
						RING_VM_IR_SETINTREG(x);
						RING_VM_IR_SETSMALLINTREG(ring_list_getlisttype_gc(
						    pVM->pRingState, ((List *)RING_VM_STACK_READP)));
						/* Check if we have ICO_PUSHV */
						RING_VM_IR_SETFLAGREG2(RING_VM_IR_OPCODEVALUE(pVM->nPC - 1) ==
								       ICO_PUSHV);
						break;
					}
				}
			}
		}
	}
	/* Save Scope in nLoadAddressScope */
	if (pVM->nLoadAddressScope == RING_VARSCOPE_NOTHING) {
		pVM->nLoadAddressScope = pVM->nVarScope;
	}
}

void ring_vm_assignment(VM *pVM) {
	List *pVar, *pList, *pTempList, *pObj;
	Item *pItem;
	String *pStr1, *pString;
	const char *cOP;
	void *pPtr;
	double nNum1;
	unsigned int nBeforeEqual, nType;
	nBeforeEqual = pVM->nBeforeEqual;
	pVM->nBeforeEqual = OP_EQUAL;
	switch (RING_VM_STACK_PREVOBJTYPE) {
	case RING_OBJTYPE_SUBSTRING:
		if (nBeforeEqual == OP_EQUAL) {
			ring_vm_stringassignment(pVM);
		} else {
			ring_vm_error(pVM, RING_VM_ERROR_BADVALUES);
		}
		break;
	case RING_OBJTYPE_LISTITEM:
		ring_vm_listassignment(pVM, nBeforeEqual);
		break;
	case RING_OBJTYPE_VARIABLE:
		if (RING_VM_STACK_ISSTRING) {
			pStr1 = RING_VM_STACK_GETSTRINGRAW;
			RING_VM_STACK_POP;
			pVar = (List *)RING_VM_STACK_READP;
			RING_VM_STACK_POP;
			/* Check Before Assignment */
			if (ring_vm_gc_checkbeforeassignment(pVM, pVar)) {
				return;
			}
			if (nBeforeEqual == OP_EQUAL) {
				ring_vm_gc_checkupdatereference(pVM, pVar);
				RING_VAR_SETTYPE(pVar, RING_VM_STRING);
				RING_VAR_SETSTRING2_GC(pVM->pRingState, pVar, ring_string_get(pStr1),
						       ring_string_size(pStr1));
			} else if (ring_vm_varcontainsobjhaveoperatormethod(pVM, pVar)) {
				pObj = RING_VAR_GETLIST(pVar);
				cOP = ring_scanner_getmulticharoperatortext(pVM->pRingState, nBeforeEqual);
				ring_vm_oop_operatoroverloading2(pVM, pObj, cOP, RING_OOPARA_STRING,
								 ring_string_get(pStr1), RING_NOVALUE, NULL,
								 RING_OBJTYPE_NOTYPE);
			} else if (nBeforeEqual == OP_PLUSEQUAL) {
				/* Check NULL Variable */
				if (RING_VAR_GETTYPE(pVar) == RING_VM_NULL) {
					ring_vm_error2(pVM, RING_VM_ERROR_USINGNULLVARIABLE, RING_VAR_GETNAME(pVar));
					return;
				}
				if (RING_VAR_ISSTRING(pVar)) {
					pString = RING_VAR_GETSTRINGOBJ(pVar);
					ring_string_add2_gc(pVM->pRingState, pString, ring_string_get(pStr1),
							    ring_string_size(pStr1));
				} else if (RING_VAR_ISNUMBER(pVar)) {
					nNum1 = ring_vm_stringtonum(pVM, ring_string_get(pStr1));
					RING_VM_RETURNIFACTIVECATCH;
					RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, RING_VAR_GETNUMBER(pVar) + nNum1);
				} else {
					ring_vm_error(pVM, RING_VM_ERROR_BADVALUES);
				}
			} else {
				ring_vm_error(pVM, RING_VM_ERROR_BADVALUES);
			}
		} else if (RING_VM_STACK_ISNUMBER) {
			nNum1 = RING_VM_STACK_READN;
			RING_VM_STACK_POP;
			pVar = (List *)RING_VM_STACK_READP;
			RING_VM_STACK_POP;
			/* Check Before Assignment */
			if (ring_vm_gc_checkbeforeassignment(pVM, pVar)) {
				return;
			}
			if (nBeforeEqual == OP_EQUAL) {
				ring_vm_gc_checkupdatereference(pVM, pVar);
				RING_VAR_SETTYPE(pVar, RING_VM_NUMBER);
				RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, nNum1);
			} else {
				/* Check NULL Variable */
				if (RING_VAR_GETTYPE(pVar) == RING_VM_NULL) {
					ring_vm_error2(pVM, RING_VM_ERROR_USINGNULLVARIABLE, RING_VAR_GETNAME(pVar));
					return;
				}
				ring_vm_beforeequallist(pVM, pVar, nNum1, nBeforeEqual);
			}
		} else if (RING_VM_STACK_ISPOINTER) {
			if ((RING_VM_STACK_OBJTYPE == RING_OBJTYPE_VARIABLE) ||
			    (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_LISTITEM)) {
				/* Get The Source List */
				pPtr = RING_VM_STACK_READP;
				nType = RING_VM_STACK_OBJTYPE;
				if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_VARIABLE) {
					pVar = RING_VAR_GETLIST((List *)RING_VM_STACK_READP);
				} else {
					pItem = (Item *)RING_VM_STACK_READP;
					pVar = ring_item_getlist(pItem);
				}
				RING_VM_STACK_POP;
				/* Check if we are assigning the list to itself */
				if (RING_VAR_GETLIST((List *)RING_VM_STACK_READP) == pVar) {
					return;
				}
				pTempList = NULL;
				if (ring_list_isref_gc(pVM->pRingState, pVar) ||
				    ring_list_iscopybyref_gc(pVM->pRingState, pVar)) {
					pList = pVar;
				} else if (nBeforeEqual == OP_EQUAL) {
					/* We use (Temp) List - to avoid problems when coping from parent list to child
					 * list */
					pTempList = ring_list_new_gc(pVM->pRingState, RING_ZERO);
					ring_vm_listcopy(pVM, pTempList, pVar);
					pList = pTempList;
				} else {
					/* Operators like += and -= don't use the copy */
					pList = NULL;
				}
				pVar = (List *)RING_VM_STACK_READP;
				RING_VM_STACK_POP;
				/* Check Before Assignment */
				if (ring_vm_gc_checkbeforeassignment(pVM, pVar)) {
					if (pTempList != NULL) {
						ring_list_delete_gc(pVM->pRingState, pTempList);
					}
					return;
				}
				if (nBeforeEqual == OP_EQUAL) {
					RING_VAR_SETTYPE(pVar, RING_VM_LIST);
					/* Copy The List */
					if (ring_list_isref_gc(pVM->pRingState, pList)) {
						RING_VAR_ASSIGNREF(pVM->pRingState, pList, pVar);
					} else {
						RING_VAR_SETLIST_GC(pVM->pRingState, pVar);
						if (ring_list_iscopybyref_gc(pVM->pRingState, pList)) {
							ring_list_disablecopybyref_gc(pVM->pRingState, pList);
							ring_list_swaptwolists_gc(pVM->pRingState,
										  RING_VAR_GETLIST(pVar), pList);
						} else {
							ring_vm_listcopy(pVM, RING_VAR_GETLIST(pVar), pList);
							ring_list_delete_gc(pVM->pRingState, pList);
						}
						/* Update self object pointer */
						if (ring_vm_oop_isobject(pVM, RING_VAR_GETLIST(pVar))) {
							ring_vm_oop_updateselfpointer(pVM, RING_VAR_GETLIST(pVar),
										      RING_OBJTYPE_VARIABLE, pVar);
						}
					}
				} else if (ring_vm_varcontainsobjhaveoperatormethod(pVM, pVar)) {
					pObj = RING_VAR_GETLIST(pVar);
					cOP = ring_scanner_getmulticharoperatortext(pVM->pRingState, nBeforeEqual);
					ring_vm_oop_operatoroverloading2(pVM, pObj, cOP, RING_OOPARA_POINTER,
									 RING_CSTR_EMPTY, RING_NOVALUE, pPtr, nType);
				} else {
					ring_vm_error(pVM, RING_VM_ERROR_BADVALUES);
				}
			}
		} else {
			ring_vm_error(pVM, RING_VM_ERROR_BADVALUES);
		}
		break;
	default:
		ring_vm_error(pVM, RING_VM_ERROR_ASSIGNNOTVARIABLE);
	}
	/* Clear Assignment Pointer */
	pVM->pAssignment = NULL;
}

void ring_vm_inc(VM *pVM) {
	List *pVar;
	if (ring_vm_findvar(pVM, RING_VM_IR_READC) == 0) {
		ring_vm_newvar(pVM, RING_VM_IR_READC);
	}
	if ((RING_VM_SCOPESCOUNT == 1) && (pVM->pActiveMem == ring_vm_getglobalscope(pVM))) {
		/* Replace ICO_INC with IncP for better performance */
		RING_VM_IR_OPCODE = ICO_INCP;
		RING_VM_IR_SETREG1TOPOINTERFROMSTACK;
	}
	pVar = (List *)RING_VM_STACK_READP;
	RING_VM_STACK_POP;
	RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, RING_VAR_GETNUMBER(pVar) + 1);
}

void ring_vm_loadapushv(VM *pVM) {
	if (ring_vm_findvar(pVM, RING_VM_IR_READC) == 0) {
		ring_vm_newvar(pVM, RING_VM_IR_READC);
		/* Support for private attributes */
		ring_vm_setvarprivateflag(pVM, (List *)RING_VM_STACK_READP, pVM->lPrivateFlag);
	}
	if ((pVM->nVarScope == RING_VARSCOPE_GLOBAL) &&
	    !((RING_VM_STACK_OBJTYPE == RING_OBJTYPE_VARIABLE) && ring_vm_checknull(pVM, RING_CHECKNULL_NOERROR))) {
		/* Replace LoadAPushV with PUSHPV for better performance */
		RING_VM_IR_OPCODE = ICO_PUSHPV;
		RING_VM_IR_ITEMSETPOINTER(RING_VM_IR_ITEM(RING_VM_IR_REG2), RING_VM_STACK_READP);
		RING_VM_IR_SETINTREG(pVM->nActiveScopeID);
		RING_VM_IR_SETREG2TYPE(RING_VM_REGTYPE_POINTER);
	}
	ring_vm_pushv(pVM);
}

void ring_vm_newline(VM *pVM) {
	RING_VM_IR_SETLINENUMBER(RING_VM_IR_READI);
	RING_VM_TRACEEVENT(RING_VM_TRACEEVENT_NEWLINE);
	if (RING_VM_IR_READIVALUE(RING_VM_IR_REG2)) {
		ring_vm_oop_internalcallforbracemethod(pVM, RING_CSTR_BRACENEWLINE);
	}
}

void ring_vm_freestack(VM *pVM) {
	unsigned int nSP;
	/* Clear Assignment Pointer */
	pVM->pAssignment = NULL;
	/* Clear Load Address Scope Information */
	pVM->nLoadAddressScope = RING_VARSCOPE_NOTHING;
	/* Clear the Exit Command flag */
	pVM->lExitFlag = 0;
	/* In the class region */
	if (pVM->nInClassRegion) {
		/*
		**  Description
		**  In the class Region we don't free stack to support Object + New Object
		**  So we can add objects quickly to lists and access them using braces { }
		**  But If we did this only we may get stack overflow if we did some work in the class region like
		**  Using Switch (Which use duplication) or calling functions without storing the output using
		*Assignment
		**  To solve this situation we Use RING_VM_FREE_STACK_IN_CLASS_REGION_AFTER
		**  So we can support Object + New Object and avoid Stack Overflow too!
		**  This feature is GREAT in the language where we can quickly move applications from
		**  Using procedural programming and global variables to Classes and Object Attributes
		*/
		nSP = ring_vm_newobjectstackpointer(pVM);
		if (pVM->nSP > nSP + RING_VM_FREE_STACK_IN_CLASS_REGION_AFTER) {
			pVM->nSP = nSP + RING_VM_FREE_STACK_IN_CLASS_REGION_AFTER;
		}
	} else if ((RING_VM_FUNCCALLSCOUNT == 0) && (pVM->lInsideBraceFlag == 0)) {
		pVM->nSP = 0;
		pVM->nFuncSP = 0;
	} else {
		if (pVM->lInsideBraceFlag == 0) {
			pVM->nSP = pVM->nFuncSP;
		} else {
			ring_vm_oop_bracestack(pVM);
		}
	}
	/* Take in mind calling Eval() */
	if (pVM->nSP < pVM->nEvalSP) {
		pVM->nSP = pVM->nEvalSP;
	}
}

int ring_vm_istemplistinscope(VM *pVM, List *pVar) {
	List *pTempMem, *pItemList;
	unsigned int x, y;
	if (RING_VM_FUNCCALLSCOUNT > 0) {
		pTempMem = pVM->aFuncCall[pVM->nCurrentFuncCall].pTempMem;
	} else {
		pTempMem = pVM->pTempMem;
	}
	for (x = ring_list_getsize(pTempMem); x >= 1; x--) {
		if (ring_list_islist(pTempMem, x)) {
			pItemList = ring_list_getlist(pTempMem, x);
			if (pItemList == pVar) {
				return RING_TRUE;
			}
			if ((ring_list_getsize(pItemList) == RING_TEMPLIST_SIZE) &&
			    ring_list_isint(pItemList, RING_TEMPLIST_PC) &&
			    ring_list_islist(pItemList, RING_TEMPLIST_LIST)) {
				pItemList = ring_list_getlist(pItemList, RING_TEMPLIST_LIST);
				for (y = ring_list_getsize(pItemList); y >= 1; y--) {
					if (ring_list_islist(pItemList, y) &&
					    (ring_list_getlist(pItemList, y) == pVar)) {
						return RING_TRUE;
					}
				}
			}
		}
	}
	return RING_FALSE;
}

void ring_vm_setreference(VM *pVM) {
	List *pList;
	unsigned int nType;
	void *pPointer;
	/*
	**  Check if we have value (string/number) not variable
	**  In this case we need assignment
	*/
	if (!RING_VM_STACK_ISPOINTER) {
		ring_vm_assignment(pVM);
		return;
	}
	/* Read Source */
	pPointer = RING_VM_STACK_READP;
	nType = RING_VM_STACK_OBJTYPE;
	/* Check if the source is (For-In) temp. list */
	if ((RING_VM_IR_READI == RING_TRUE) && (nType == RING_OBJTYPE_VARIABLE)) {
		if (ring_vm_checknull(pVM, RING_CHECKNULL_SHOWERROR)) {
			return;
		}
		pList = (List *)pPointer;
		if (RING_VAR_ISLIST(pList) && ring_vm_istemplistinscope(pVM, pList)) {
			pList = (List *)ring_itemarray_getpointer(pVM->aStack, pVM->nSP - 1);
			ring_vm_gc_checkupdatereference(pVM, pList);
			if (RING_VAR_GETTYPE(pList) == RING_VM_POINTER) {
				RING_VAR_SETTYPE(pList, RING_VM_STRING);
				RING_VAR_SETSTRING_GC(pVM->pRingState, pList, RING_CSTR_EMPTY);
			}
			ring_vm_assignment(pVM);
			return;
		}
		if (RING_VAR_ISLIST(pList) || RING_VAR_ISSTRING(pList)) {
			/* Using (For-In) over a variable */
			pPointer = ring_list_getitem_gc(pVM->pRingState, (List *)pPointer, RING_VAR_VALUE);
			nType = RING_OBJTYPE_LISTITEM;
		}
	}
	RING_VM_STACK_POP;
	/* Read Destination */
	pList = (List *)RING_VM_STACK_READP;
	RING_VM_STACK_POP;
	/* Reference Counting to Destination before copy from Source */
	ring_vm_gc_checkupdatereference(pVM, pList);
	/* Copy by reference */
	RING_VAR_SETTYPE(pList, RING_VM_POINTER);
	RING_VAR_SETPOINTER_GC(pVM->pRingState, pList, pPointer);
	if (RING_VAR_HASPVALUETYPE(pList)) {
		RING_VAR_SETPVALUETYPE(pList, nType);
	} else {
		/* Happens when the (For-in) loop variable is similar to Function Argument */
		ring_list_addint_gc(pVM->pRingState, pList, nType);
	}
	/* Reference Counting (To Source After copy to Destination) */
	RING_VAR_CHECKNEWREFERENCE(pVM, pPointer, nType, pList);
}

void ring_vm_beforeequallist(VM *pVM, List *pVar, double nNum1, int nBeforeEqual) {
	String *pString;
	char cStr[RING_MEDIUMBUF];
	RING_LONGLONG nOutput;
	List *pObj;
	const char *cOP;
	if ((nBeforeEqual >= OP_BITANDEQUAL) && (nBeforeEqual <= OP_SHREQUAL) && RING_VAR_ISNUMBER(pVar)) {
		if (RING_VM_OUTOFINT64(nNum1) || RING_VM_OUTOFINT64(RING_VAR_GETNUMBER(pVar))) {
			ring_vm_error(pVM, RING_VM_ERROR_VALUEERROR);
			return;
		}
	}
	if (RING_VAR_ISNUMBER(pVar)) {
		switch (nBeforeEqual) {
		case OP_PLUSEQUAL:
			RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, RING_VAR_GETNUMBER(pVar) + nNum1);
			break;
		case OP_MINUSEQUAL:
			RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, RING_VAR_GETNUMBER(pVar) - nNum1);
			break;
		case OP_MULEQUAL:
			RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, RING_VAR_GETNUMBER(pVar) * nNum1);
			break;
		case OP_DIVEQUAL:
			if (nNum1 == RING_ZERO) {
				ring_vm_error(pVM, RING_VM_ERROR_DIVIDEBYZERO);
				return;
			}
			RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, RING_VAR_GETNUMBER(pVar) / nNum1);
			break;
		case OP_MODEQUAL:
			if (nNum1 == RING_ZERO) {
				ring_vm_error(pVM, RING_VM_ERROR_DIVIDEBYZERO);
				return;
			}
			RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, fmod(RING_VAR_GETNUMBER(pVar), nNum1));
			break;
		case OP_BITANDEQUAL:
			RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar,
					      (double)((RING_LONGLONG)RING_VAR_GETNUMBER(pVar) & (RING_LONGLONG)nNum1));
			break;
		case OP_BITOREQUAL:
			RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar,
					      (double)((RING_LONGLONG)RING_VAR_GETNUMBER(pVar) | (RING_LONGLONG)nNum1));
			break;
		case OP_BITXOREQUAL:
			RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar,
					      (double)((RING_LONGLONG)RING_VAR_GETNUMBER(pVar) ^ (RING_LONGLONG)nNum1));
			break;
		case OP_SHLEQUAL:
			/* Check values */
			if (nNum1 < RING_ZERO) {
				ring_vm_error(pVM, RING_VM_ERROR_VALUEERROR);
			} else if (nNum1 == RING_ZERO) {
				break;
			} else if (nNum1 >= (sizeof(RING_LONGLONG) * RING_BYTEBITS)) {
				RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, RING_ZERO);
			} else {
				nOutput = (RING_LONGLONG)((RING_UNSIGNEDLONGLONG)(RING_LONGLONG)RING_VAR_GETNUMBER(pVar)
							  << (RING_LONGLONG)nNum1);
				RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, (double)nOutput);
			}
			break;
		case OP_SHREQUAL:
			/* Check values */
			if (nNum1 < RING_ZERO) {
				ring_vm_error(pVM, RING_VM_ERROR_VALUEERROR);
			} else if (nNum1 == RING_ZERO) {
				break;
			} else if (nNum1 >= (sizeof(RING_LONGLONG) * RING_BYTEBITS)) {
				RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, RING_ZERO);
			} else {
				nOutput = (RING_LONGLONG)RING_VAR_GETNUMBER(pVar) >> (RING_LONGLONG)nNum1;
				RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, (double)nOutput);
			}
			break;
		case OP_POWEQUAL:
			RING_VAR_SETNUMBER_GC(pVM->pRingState, pVar, pow(RING_VAR_GETNUMBER(pVar), nNum1));
			break;
		}
	} else if ((RING_VAR_ISSTRING(pVar) == 1) && (nBeforeEqual == OP_PLUSEQUAL)) {
		pString = RING_VAR_GETSTRINGOBJ(pVar);
		ring_string_add_gc(pVM->pRingState, pString, ring_vm_numtostring(pVM, nNum1, cStr));
	} else if (ring_vm_varcontainsobjhaveoperatormethod(pVM, pVar)) {
		pObj = RING_VAR_GETLIST(pVar);
		cOP = ring_scanner_getmulticharoperatortext(pVM->pRingState, nBeforeEqual);
		ring_vm_oop_operatoroverloading2(pVM, pObj, cOP, RING_OOPARA_NUMBER, RING_CSTR_EMPTY, nNum1, NULL,
						 RING_OBJTYPE_NOTYPE);
	} else {
		ring_vm_error(pVM, RING_VM_ERROR_BADVALUES);
	}
}

void ring_vm_beforeequalitem(VM *pVM, Item *pItem, double nNum1, int nBeforeEqual) {
	String *pString;
	char cStr[RING_MEDIUMBUF];
	RING_LONGLONG nOutput;
	List *pObj;
	const char *cOP;
	if ((nBeforeEqual >= OP_BITANDEQUAL) && (nBeforeEqual <= OP_SHREQUAL) && ring_item_isdouble(pItem)) {
		if (RING_VM_OUTOFINT64(nNum1) || RING_VM_OUTOFINT64(ring_item_getdouble(pItem))) {
			ring_vm_error(pVM, RING_VM_ERROR_VALUEERROR);
			return;
		}
	}
	if (ring_item_isdouble(pItem)) {
		switch (nBeforeEqual) {
		case OP_PLUSEQUAL:
			ring_item_setdouble_gc(pVM->pRingState, pItem, ring_item_getdouble(pItem) + nNum1);
			break;
		case OP_MINUSEQUAL:
			ring_item_setdouble_gc(pVM->pRingState, pItem, ring_item_getdouble(pItem) - nNum1);
			break;
		case OP_MULEQUAL:
			ring_item_setdouble_gc(pVM->pRingState, pItem, ring_item_getdouble(pItem) * nNum1);
			break;
		case OP_DIVEQUAL:
			if (nNum1 == RING_ZERO) {
				ring_vm_error(pVM, RING_VM_ERROR_DIVIDEBYZERO);
				return;
			}
			ring_item_setdouble_gc(pVM->pRingState, pItem, ring_item_getdouble(pItem) / nNum1);
			break;
		case OP_MODEQUAL:
			if (nNum1 == RING_ZERO) {
				ring_vm_error(pVM, RING_VM_ERROR_DIVIDEBYZERO);
				return;
			}
			ring_item_setdouble_gc(pVM->pRingState, pItem, fmod(ring_item_getdouble(pItem), nNum1));
			break;
		case OP_BITANDEQUAL:
			ring_item_setdouble_gc(
			    pVM->pRingState, pItem,
			    (double)((RING_LONGLONG)ring_item_getdouble(pItem) & (RING_LONGLONG)nNum1));
			break;
		case OP_BITOREQUAL:
			ring_item_setdouble_gc(
			    pVM->pRingState, pItem,
			    (double)((RING_LONGLONG)ring_item_getdouble(pItem) | (RING_LONGLONG)nNum1));
			break;
		case OP_BITXOREQUAL:
			ring_item_setdouble_gc(
			    pVM->pRingState, pItem,
			    (double)((RING_LONGLONG)ring_item_getdouble(pItem) ^ (RING_LONGLONG)nNum1));
			break;
		case OP_SHLEQUAL:
			/* Check values */
			if (nNum1 < RING_ZERO) {
				ring_vm_error(pVM, RING_VM_ERROR_VALUEERROR);
			} else if (nNum1 == RING_ZERO) {
				break;
			} else if (nNum1 >= (sizeof(RING_LONGLONG) * RING_BYTEBITS)) {
				ring_item_setdouble_gc(pVM->pRingState, pItem, RING_ZERO);
			} else {
				nOutput =
				    (RING_LONGLONG)((RING_UNSIGNEDLONGLONG)(RING_LONGLONG)ring_item_getdouble(pItem)
						    << (RING_LONGLONG)nNum1);
				ring_item_setdouble_gc(pVM->pRingState, pItem, (double)nOutput);
			}
			break;
		case OP_SHREQUAL:
			/* Check values */
			if (nNum1 < RING_ZERO) {
				ring_vm_error(pVM, RING_VM_ERROR_VALUEERROR);
			} else if (nNum1 == RING_ZERO) {
				break;
			} else if (nNum1 >= (sizeof(RING_LONGLONG) * RING_BYTEBITS)) {
				ring_item_setdouble_gc(pVM->pRingState, pItem, (double)RING_ZERO);
			} else {
				nOutput = (RING_LONGLONG)ring_item_getdouble(pItem) >> (RING_LONGLONG)nNum1;
				ring_item_setdouble_gc(pVM->pRingState, pItem, (double)nOutput);
			}
			break;
		case OP_POWEQUAL:
			ring_item_setdouble_gc(pVM->pRingState, pItem, pow(ring_item_getdouble(pItem), nNum1));
			break;
		}
	} else if ((ring_item_isstring(pItem) == 1) && (nBeforeEqual == OP_PLUSEQUAL)) {
		pString = ring_item_getstring(pItem);
		ring_string_add_gc(pVM->pRingState, pString, ring_vm_numtostring(pVM, nNum1, cStr));
	} else if (ring_vm_itemcontainsobjhaveoperatormethod(pVM, pItem)) {
		pObj = ring_item_getlist(pItem);
		cOP = ring_scanner_getmulticharoperatortext(pVM->pRingState, nBeforeEqual);
		ring_vm_oop_operatoroverloading2(pVM, pObj, cOP, RING_OOPARA_NUMBER, RING_CSTR_EMPTY, nNum1, NULL,
						 RING_OBJTYPE_NOTYPE);
	} else {
		ring_vm_error(pVM, RING_VM_ERROR_BADVALUES);
	}
}

unsigned int ring_vm_varcontainsobjhaveoperatormethod(VM *pVM, List *pVar) {
	List *pObj;
	if (RING_VAR_ISLIST(pVar)) {
		pObj = RING_VAR_GETLIST(pVar);
		if (ring_vm_oop_isobject(pVM, pObj) && ring_vm_oop_ismethod(pVM, pObj, RING_CSTR_OPERATOR)) {
			return RING_TRUE;
		}
	}
	return RING_FALSE;
}

unsigned int ring_vm_itemcontainsobjhaveoperatormethod(VM *pVM, Item *pItem) {
	List *pObj;
	if (ring_item_islist(pItem)) {
		pObj = ring_item_getlist(pItem);
		if (ring_vm_oop_isobject(pVM, pObj) && ring_vm_oop_ismethod(pVM, pObj, RING_CSTR_OPERATOR)) {
			return RING_TRUE;
		}
	}
	return RING_FALSE;
}

void ring_vm_plusplus(VM *pVM) {
	List *pList, *pObj;
	Item *pItem;
	if (RING_VM_STACK_ISPOINTER) {
		if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_VARIABLE) {
			pList = (List *)RING_VM_STACK_READP;
			if (RING_VAR_ISNUMBER(pList)) {
				RING_VAR_SETNUMBER_GC(pVM->pRingState, pList, RING_VAR_GETNUMBER(pList) + 1);
				return;
			} else if (ring_vm_varcontainsobjhaveoperatormethod(pVM, pList)) {
				pObj = RING_VAR_GETLIST(pList);
				ring_vm_oop_operatoroverloading2(pVM, pObj, "++", RING_OOPARA_NUMBER, RING_CSTR_EMPTY,
								 RING_ONE, NULL, RING_OBJTYPE_NOTYPE);
				return;
			}
		} else if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_LISTITEM) {
			pItem = (Item *)RING_VM_STACK_READP;
			if (ring_item_isdouble(pItem)) {
				ring_item_setdouble_gc(pVM->pRingState, pItem, ring_item_getdouble(pItem) + 1);
				return;
			} else if (ring_vm_itemcontainsobjhaveoperatormethod(pVM, pItem)) {
				pObj = ring_item_getlist(pItem);
				ring_vm_oop_operatoroverloading2(pVM, pObj, "++", RING_OOPARA_NUMBER, RING_CSTR_EMPTY,
								 RING_ONE, NULL, RING_OBJTYPE_NOTYPE);
				return;
			}
		}
	} else if (RING_VM_STACK_ISNUMBER) {
		RING_VM_STACK_SETNVALUE(RING_VM_STACK_READN + 1);
		return;
	}
	ring_vm_error(pVM, RING_VM_ERROR_BADVALUES);
}

void ring_vm_minusminus(VM *pVM) {
	List *pList, *pObj;
	Item *pItem;
	if (RING_VM_STACK_ISPOINTER) {
		if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_VARIABLE) {
			pList = (List *)RING_VM_STACK_READP;
			if (RING_VAR_ISNUMBER(pList)) {
				RING_VAR_SETNUMBER_GC(pVM->pRingState, pList, RING_VAR_GETNUMBER(pList) - 1);
				return;
			} else if (ring_vm_varcontainsobjhaveoperatormethod(pVM, pList)) {
				pObj = RING_VAR_GETLIST(pList);
				ring_vm_oop_operatoroverloading2(pVM, pObj, "--", RING_OOPARA_NUMBER, RING_CSTR_EMPTY,
								 RING_ONE, NULL, RING_OBJTYPE_NOTYPE);
				return;
			}
		} else if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_LISTITEM) {
			pItem = (Item *)RING_VM_STACK_READP;
			if (ring_item_isdouble(pItem)) {
				ring_item_setdouble_gc(pVM->pRingState, pItem, ring_item_getdouble(pItem) - 1);
				return;
			} else if (ring_vm_itemcontainsobjhaveoperatormethod(pVM, pItem)) {
				pObj = ring_item_getlist(pItem);
				ring_vm_oop_operatoroverloading2(pVM, pObj, "--", RING_OOPARA_NUMBER, RING_CSTR_EMPTY,
								 RING_ONE, NULL, RING_OBJTYPE_NOTYPE);
				return;
			}
		}
	} else if (RING_VM_STACK_ISNUMBER) {
		RING_VM_STACK_SETNVALUE(RING_VM_STACK_READN - 1);
		return;
	}
	ring_vm_error(pVM, RING_VM_ERROR_BADVALUES);
}

void ring_vm_assignmentpointer(VM *pVM) {
	List *pList, *pList2;
	Item *pItem;
	unsigned int x, lCont;
	/* Check Instruction Parameters */
	if (RING_VM_IR_READI == 1) {
		/*
		**  We have this option with New Lists and  New Objects only
		**  We will accept this option only when we have the setter method
		*/
		if (pVM->nNoSetterMethod == RING_NOSETTERMETHOD_DEFAULT) {
			pVM->lNoAssignment = RING_TRUE;
		} else {
			/* Tell the ICO_SETPROPERTY instruction to be disabled */
			pVM->nNoSetterMethod = RING_NOSETTERMETHOD_IGNORESETPROPERTY;
		}
	} else if (RING_VM_IR_READI == 2) {
		/*
		**  Used for new Object().Method()  (i.e. classing a method after calling init() method)
		**  In this case we don't change pVM->nNoSetterMethod
		*/
		pVM->lNoAssignment = RING_TRUE;
	}
	if (pVM->lNoAssignment == RING_FALSE) {
		pVM->pAssignment = RING_VM_STACK_READP;
		RING_VM_STACK_ASSIGNMENTFLAG = RING_TRUE;
		/* Check trying to change the self pointer */
		pList = NULL;
		lCont = RING_FALSE;
		if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_VARIABLE) {
			if (RING_VAR_ISLIST((List *)pVM->pAssignment)) {
				pList = RING_VAR_GETLIST((List *)pVM->pAssignment);
				lCont = RING_TRUE;
			}
		} else if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_LISTITEM) {
			pItem = (Item *)pVM->pAssignment;
			if (ring_item_gettype(pItem) == ITEMTYPE_LIST) {
				pList = ring_item_getlist(pItem);
				lCont = RING_TRUE;
			}
		}
		if (!lCont) {
			return;
		}
		if (pVM->nCurrentObjState && ring_vm_oop_isobject(pVM, pList)) {
			/* We loop to prevent passing self to function that destroy the self */
			for (x = 1; x <= pVM->nCurrentObjState; x++) {
				if (RING_OBJECT_GETOBJECTDATA(pList) == pVM->aObjState[x].pScope) {
					if ((ring_list_getrefcount_gc(pVM->pRingState, pList) == 1) ||
					    pVM->lSelfLoadA) {
						pVM->lSelfLoadA = 0;
						ring_vm_error(pVM, RING_VM_ERROR_TRYINGTOMODIFYTHESELFPOINTER);
						return;
					}
				}
			}
		}
	} else {
		pVM->lNoAssignment = RING_FALSE;
	}
}

void ring_vm_freeloadaddressscope(VM *pVM) {
	/* Clear Load Address Scope Information */
	pVM->nLoadAddressScope = RING_VARSCOPE_NOTHING;
}

void ring_vm_loadaddressfirst(VM *pVM) {
	pVM->lFirstAddress = 1;
	ring_vm_loadaddress(pVM);
	pVM->lFirstAddress = 0;
}

void ring_vm_printstack(VM *pVM) {
	unsigned int x, nSP;
	printf("\n*****************************************\n");
	printf("Stack Size %u \n", pVM->nSP);
	nSP = pVM->nSP;
	if (nSP > 0) {
		for (x = 1; x <= nSP; x++) {
			/* Print Values */
			if (RING_VM_STACK_ISSTRING) {
				printf("(String) : %s  \n", RING_VM_STACK_READC);
			} else if (RING_VM_STACK_ISNUMBER) {
				printf("(Number) : %f  \n", RING_VM_STACK_READN);
			} else if (RING_VM_STACK_ISPOINTER) {
				printf("(Pointer) : %p  \n", RING_VM_STACK_READP);
				if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_VARIABLE) {
					printf("(Pointer Type) : Variable \n");
					ring_list_print2((List *)RING_VM_STACK_READP, pVM->nDecimals);
				} else if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_LISTITEM) {
					printf("(Pointer Type) : ListItem \n");
					ring_item_print_gc(pVM->pRingState, (Item *)RING_VM_STACK_READP);
				}
			}
			RING_VM_STACK_POP;
			printf("\n*****************************************\n");
		}
	}
}

void ring_vm_len(VM *pVM) {
	unsigned int nSize;
	List *pVar, *pList;
	Item *pItem;
	String *pString;
	if (RING_VM_STACK_ISSTRING) {
		nSize = RING_VM_STACK_STRINGSIZE;
		RING_VM_STACK_POP;
		RING_VM_STACK_PUSHNVALUE(nSize);
	} else if (RING_VM_STACK_ISNUMBER) {
		ring_vm_error(pVM, RING_VM_ERROR_FORLOOPDATATYPE);
	} else if (RING_VM_STACK_ISPOINTER) {
		if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_VARIABLE) {
			pVar = (List *)RING_VM_STACK_READP;
			if (RING_VAR_ISLIST(pVar)) {
				pList = RING_VAR_GETLIST(pVar);
				if (ring_vm_oop_isobject(pVM, pList) == 0) {
					RING_VM_STACK_POP;
					RING_VM_STACK_PUSHNVALUE(ring_list_getsize(pList));
				} else {
					ring_vm_exprnpoo(pVM, RING_CSTR_LEN, RING_NOVALUE);
				}
			} else if (RING_VAR_ISSTRING(pVar)) {
				nSize = RING_VAR_GETSTRINGSIZE(pVar);
				RING_VM_STACK_POP;
				RING_VM_STACK_PUSHNVALUE(nSize);
			} else {
				ring_vm_error(pVM, RING_VM_ERROR_FORLOOPDATATYPE);
			}
		} else if (RING_VM_STACK_OBJTYPE == RING_OBJTYPE_LISTITEM) {
			pItem = (Item *)RING_VM_STACK_READP;
			switch (pItem->nType) {
			case ITEMTYPE_STRING:
				pString = ring_item_getstring(pItem);
				RING_VM_STACK_POP;
				RING_VM_STACK_PUSHNVALUE(ring_string_size(pString));
				break;
			case ITEMTYPE_LIST:
				pList = ring_item_getlist(pItem);
				if (ring_vm_oop_isobject(pVM, pList) == 0) {
					RING_VM_STACK_POP;
					RING_VM_STACK_PUSHNVALUE(ring_list_getsize(pList));
				} else {
					ring_vm_exprnpoo(pVM, RING_CSTR_LEN, RING_NOVALUE);
				}
				break;
			default:
				ring_vm_error(pVM, RING_VM_ERROR_FORLOOPDATATYPE);
			}
		} else {
			ring_vm_error(pVM, RING_VM_ERROR_FORLOOPDATATYPE);
		}
	}
}

void ring_vm_stackswap(VM *pVM, int nSP1, int nSP2) {
	Item vTempItem;
	vTempItem = pVM->aStack[nSP1];
	pVM->aStack[nSP1] = pVM->aStack[nSP2];
	pVM->aStack[nSP2] = vTempItem;
}

unsigned int ring_vm_isinsideloop(VM *pVM) {
	FuncCall *pFuncCall;
	if (RING_VM_FUNCCALLSCOUNT) {
		pFuncCall = RING_VM_LASTFUNCCALL;
		return ring_list_getsize(pVM->pForStep) > pFuncCall->nForStep;
	}
	return ring_list_getsize(pVM->pForStep);
}

unsigned int ring_vm_isstackpointertoobjstate(VM *pVM) {
	/* This check also take in mind RING_VARSCOPE_GLOBAL and RING_VARSCOPE_DEFINEDGLOBALS */
	return (pVM->nLoadAddressScope >= RING_VARSCOPE_OBJSTATE);
}
