/* Copyright (c) 2013-2026 Mahmoud Fayed <msfclipper@yahoo.com> */

#include "ring.h"

void ring_vm_dll_loadfunctions(RingState *pRingState) {
	RING_API_REGISTER("loadlib", ring_vm_dll_loadlib);
	RING_API_REGISTER("closelib", ring_vm_dll_closelib);
}

void ring_vm_dll_loadlib(void *pPointer) {
	LpHandleType pHandle;
	const char *cDLL;
	loadlibfuncptr pFunc;
	String *pString;
	VM *pVM;
	RingState *pRingState;
	unsigned int lRegister;
	double dRegister;
	pVM = (VM *)pPointer;
	pRingState = pVM->pRingState;
	lRegister = RING_TRUE;
	if ((RING_API_PARACOUNT < 1) || (RING_API_PARACOUNT > 2)) {
		RING_API_ERROR(RING_API_MISS1PARA);
		return;
	}
	if (RING_API_PARACOUNT == 2) {
		if (RING_API_ISNUMBER(2)) {
			dRegister = RING_API_GETNUMBER(2);
			if ((dRegister < RING_ZEROF) || (dRegister != dRegister) || (dRegister > RING_ONEF)) {
				RING_API_ERROR(RING_API_BADPARARANGE);
				return;
			}
			lRegister = (unsigned int)dRegister;
		} else {
			RING_API_ERROR(RING_API_BADPARATYPE);
			return;
		}
	}
	if (RING_API_ISSTRING(1)) {
		cDLL = RING_API_GETSTRING(1);
		pHandle = LoadDLL(cDLL);
/* Check homebrew path (macOS - Apple silicon) */
#if defined(__APPLE__) || defined(__MACH__)
		if (pHandle == NULL) {
			pString = ring_string_new_gc(pRingState, "/opt/homebrew/lib/");
			ring_string_add_gc(pRingState, pString, cDLL);
			pHandle = LoadDLL(ring_string_get(pString));
			ring_string_delete_gc(pRingState, pString);
		}
#endif
		if (pHandle == NULL) {
			printf("\n%s%s", RING_DLL_LIBFILEMSG, cDLL);
			RING_API_ERROR(RING_VM_ERROR_LIBLOADERROR);
			return;
		}
		if (ring_list_findpointer_gc(pRingState, pVM->pCLibraries, pHandle)) {
			CloseDLL(pHandle);
			RING_API_RETCPOINTER(pHandle, RING_VM_POINTER_DLL);
			return;
		}
		pFunc = (loadlibfuncptr)GetDLLFunc(pHandle, RING_DLL_INITFUNC);
		if (pFunc == NULL) {
			printf("\n%s%s", RING_DLL_LIBFILEMSG, RING_API_GETSTRING(1));
			CloseDLL(pHandle);
			RING_API_ERROR(RING_VM_ERROR_NORINGLIBINIT);
			return;
		}
		(*pFunc)(pRingState);
		if (lRegister) {
			ring_list_addpointer_gc(pRingState, pVM->pCLibraries, pHandle);
		}
		RING_API_RETCPOINTER(pHandle, RING_VM_POINTER_DLL);
	} else {
		RING_API_ERROR(RING_API_BADPARATYPE);
	}
}

void ring_vm_dll_closelib(void *pPointer) {
	LpHandleType pHandle;
	int nIndex;
	VM *pVM;
	pVM = (VM *)pPointer;
	if (RING_API_PARACOUNT != 1) {
		RING_API_ERROR(RING_API_MISS1PARA);
		return;
	}
	if (RING_API_ISPOINTER(1)) {
		pHandle = RING_API_GETCPOINTER(1, RING_VM_POINTER_DLL);
		RING_API_CHECKNULLPOINTER(pHandle);
		/*
		**  We don't call CloseDLL() because the VM could point to the functions (Names, Managed Pointers, etc.)
		**  It's closed when the VM ends
		*/
		RING_API_SETNULLPOINTER(1);
	} else {
		RING_API_ERROR(RING_API_BADPARATYPE);
	}
}

void ring_vm_dll_closealllibs(void *pPointer) {
	unsigned int x;
	LpHandleType pHandle;
	VM *pVM;
	pVM = (VM *)pPointer;
	for (x = 1; x <= ring_list_getsize(pVM->pCLibraries); x++) {
		pHandle = ring_list_getpointer(pVM->pCLibraries, x);
		CloseDLL(pHandle);
	}
	ring_list_deleteallitems_gc(pVM->pRingState, pVM->pCLibraries);
}
