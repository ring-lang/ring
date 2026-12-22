/* Copyright (c) 2013-2026 Mahmoud Fayed <msfclipper@yahoo.com> */

#include "ring.h"

RING_API List *ring_list_new_gc(void *pState, unsigned int nSize) {
	List *pList;
	pList = (List *)ring_state_malloc(pState, sizeof(List));
	return ring_list_new2_gc(pState, pList, nSize);
}

RING_API List *ring_list_new2_gc(void *pState, List *pList, unsigned int nSize) {
	unsigned int x;
	Items *pItems, *pItemsLast;
	pList->nSize = nSize;
	if (nSize > RING_ZERO) {
		pItems = ring_items_new_gc(pState);
		/* Set Item type and value */
		ring_item_settype_gc(pState, pItems->pValue, ITEMTYPE_NUMBER);
		pList->pFirst = pItems;
		pItemsLast = pItems;
		for (x = 2; x <= nSize; x++) {
			pItems = ring_items_new_gc(pState);
			/* Set Item type and value */
			ring_item_settype_gc(pState, pItems->pValue, ITEMTYPE_NUMBER);
			pItemsLast->pNext = pItems;
			pItems->pPrev = pItemsLast;
			pItemsLast = pItems;
		}
		pList->pLast = pItems;
	} else {
		pList->pFirst = NULL;
		pList->pLast = NULL;
	}
	pList->pItemsArray = NULL;
	pList->pHashTable = NULL;
	pList->pBlocks = NULL;
	pList->pHashParent = NULL;
	pList->nIsHashMap = RING_FALSE;
	pList->nHashSubList = RING_FALSE;
	ring_list_clearcache_gc(pState, pList);
	ring_list_clearrefdata_gc(pState, pList);
	return pList;
}

RING_API List *ring_list_delete_gc(void *pState, List *pList) { return ring_list_deleteref_gc(pState, pList); }

RING_API void ring_list_deletecontent_gc(void *pState, List *pList) {
	/* Delete All Items */
	ring_list_deleteallitems_gc(pState, pList);
	ring_state_free(pState, pList);
}

RING_API void ring_list_copy_gc(void *pState, List *pNewList, List *pList) {
	unsigned int x, nMax;
	List *pNewList2, *pSubList;
	/*
	**  This function don't add a new list before copying items
	**  if you want to add a list to another one, create new list in the target then copy to it
	**  Copy Items
	*/
	nMax = ring_list_getsize(pList);
	if (nMax == 0) {
		return;
	}
	for (x = 1; x <= nMax; x++) {
		if (ring_list_isint(pList, x)) {
			ring_list_addint_gc(pState, pNewList, ring_list_getint(pList, x));
		} else if (ring_list_isdouble(pList, x)) {
			ring_list_adddouble_gc(pState, pNewList, ring_list_getdouble(pList, x));
		} else if (ring_list_isstring(pList, x)) {
			ring_list_addstring2_gc(pState, pNewList, ring_list_getstring(pList, x),
						ring_list_getstringsize(pList, x));
		} else if (ring_list_ispointer(pList, x)) {
			ring_list_addpointer_gc(pState, pNewList, ring_list_getpointer(pList, x));
		} else if (ring_list_isfuncpointer(pList, x)) {
			ring_list_addfuncpointer_gc(pState, pNewList, ring_list_getfuncpointer(pList, x));
		} else if (ring_list_islist(pList, x)) {
			pSubList = ring_list_getlist(pList, x);
			pNewList2 = ring_list_newlist_gc(pState, pNewList);
			if ((pState != NULL) && ring_list_isref_gc(pState, pSubList)) {
				ring_list_setlistbyref_gc(pState, pNewList, ring_list_getsize(pNewList), pSubList);
			} else {
				ring_list_copy_gc(pState, pNewList2, pSubList);
			}
		}
	}
}

RING_API void ring_list_deleteallitems_gc(void *pState, List *pList) {
	Items *pItems, *pItemsNext;
	pItems = pList->pLast;
	if (pItems != NULL) {
		/* Deleting an items may delete a sub list that contains this item (ref and cycle) */
		pList->pFirst = NULL;
		pList->pLast = NULL;
		pList->nSize = RING_ZERO;
		ring_list_clearcache_gc(pState, pList);
		pItemsNext = pItems;
		/* Delete Items */
		while (pItemsNext != NULL) {
			pItemsNext = pItems->pPrev;
			ring_items_delete_gc(pState, pItems);
			pItems = pItemsNext;
		}
	}
	pList->pFirst = NULL;
	pList->pLast = NULL;
	pList->nSize = 0;
	ring_list_finishdelete_gc(pState, pList);
}

RING_API void ring_list_finishdelete_gc(void *pState, List *pList) {
	ListBlocks *pBlocks;
	ring_list_clearcache_gc(pState, pList);
	/* Free HashTable */
	if (pList->pHashTable != NULL) {
		pList->pHashTable = ring_hashtable_delete_gc(pState, pList->pHashTable);
	}
	/* Delete Blocks (if we have allocated large block of memory) */
	while (pList->pBlocks != NULL) {
		/* Unregister the block */
		if (pList->pBlocks->nType == RING_LISTBLOCKTYPE_ITEM) {
			ring_state_willunregisterblock(pState, ((struct Item *)pList->pBlocks->pValue) + 1);
			ring_state_unregisterblock(pState, ((struct Item *)pList->pBlocks->pValue) + 1);
		} else if (pList->pBlocks->nType == RING_LISTBLOCKTYPE_ITEMS) {
			ring_state_unregisterblock(pState, ((struct Items *)pList->pBlocks->pValue) + 1);
		} else if (pList->pBlocks->nType == RING_LISTBLOCKTYPE_LIST) {
			ring_state_unregisterblock(pState, ((struct List *)pList->pBlocks->pValue) + 1);
		}
		ring_state_free(pState, pList->pBlocks->pValue);
		pBlocks = pList->pBlocks;
		pList->pBlocks = pBlocks->pNext;
		ring_state_free(pState, pBlocks);
	}
}

RING_API void ring_list_copy_tohighlevel_gc(void *pState, List *pNewList, List *pList) {
	unsigned int x;
	List *pNewList2;
	/*
	**  This function don't add a new list before copying items
	**  if you want to add a list to another one, create new list in the target then copy to it
	**  Copy Items
	*/
	if (ring_list_getsize(pList) == 0) {
		return;
	}
	for (x = 1; x <= ring_list_getsize(pList); x++) {
		if (ring_list_isint(pList, x)) {
			ring_list_adddouble_gc(pState, pNewList, (double)ring_list_getint(pList, x));
		} else if (ring_list_isdouble(pList, x)) {
			ring_list_adddouble_gc(pState, pNewList, ring_list_getdouble(pList, x));
		} else if (ring_list_isstring(pList, x)) {
			ring_list_addstring2_gc(pState, pNewList, ring_list_getstring(pList, x),
						ring_list_getstringsize(pList, x));
		} else if (ring_list_ispointer(pList, x)) {
			ring_list_addpointer_gc(pState, pNewList, ring_list_getpointer(pList, x));
		} else if (ring_list_islist(pList, x)) {
			pNewList2 = ring_list_newlist_gc(pState, pNewList);
			ring_list_copy_tohighlevel_gc(pState, pNewList2, ring_list_getlist(pList, x));
		}
	}
}

RING_API void ring_list_addblock_gc(void *pState, List *pList, void *pMemory, unsigned int nType) {
	ListBlocks *pBlocks;
	/* Check if we will add the first block */
	if (pList->pBlocks == NULL) {
		pList->pBlocks = (ListBlocks *)ring_state_malloc(pState, sizeof(ListBlocks));
		pList->pBlocks->pValue = pMemory;
		pList->pBlocks->pNext = NULL;
		pList->pBlocks->nType = nType;
		return;
	}
	/* Add more blocks */
	pBlocks = pList->pBlocks;
	while (pBlocks->pNext != NULL) {
		pBlocks = pBlocks->pNext;
	}
	pBlocks->pNext = (ListBlocks *)ring_state_malloc(pState, sizeof(ListBlocks));
	pBlocks->pNext->pValue = pMemory;
	pBlocks->pNext->pNext = NULL;
	pBlocks->pNext->nType = nType;
}

RING_API void ring_list_clearcache_gc(void *pState, List *pList) {
	pList->nNextItem = 0;
	pList->pLastItem = NULL;
	/* Free Items Array */
	ring_list_deletearray_gc(pState, pList);
}

RING_API void ring_list_setcache_gc(void *pState, List *pList, struct Items *pItems, unsigned int nNextItem) {
	/* Check if we can use the List Cache (We avoid this when using threads) */
	if ((pState != NULL) && (((RingState *)pState)->lUsingThreads == RING_TRUE)) {
		return;
	}
	pList->pLastItem = pItems;
	pList->nNextItem = nNextItem;
}
/* List Items */

RING_API Item *ring_list_newitem_gc(void *pState, List *pList) {
	Items *pItems;
	/* Check for overflow before adding new item */
	if (ring_list_getsize(pList) == RING_LIST_MAXSIZE) {
		printf(RING_LISTSIZEOVERFLOW);
		exit(RING_EXIT_FAIL);
	}
	pItems = ring_items_new_gc(pState);
	ring_list_newitembyitemsptr_gc(pState, pList, pItems);
	return pItems->pValue;
}

RING_API void ring_list_newitembyitemsptr_gc(void *pState, List *pList, Items *pItems) {
	if ((pList->nSize) > 0) {
		pList->pLast->pNext = pItems;
		pItems->pPrev = pList->pLast;
		pList->pLast = pItems;
		/* Refresh The Cache */
		ring_list_clearcache_gc(pState, pList);
	} else {
		pList->pFirst = pItems;
		pList->pLast = pItems;
	}
	pList->nSize++;
}

RING_API Item *ring_list_getitem_gc(void *pState, List *pList, unsigned int nIndex) {
	Items *pItems;
	Item *pItem;
	unsigned int x, lUseListCache;
	pItem = NULL;
	if (nIndex > 0 && nIndex <= ring_list_getsize(pList)) {
		/* Quickly get item from ItemsArray */
		if (pList->pItemsArray != NULL) {
			return pList->pItemsArray[nIndex - 1];
		}
		/* Avoid cache for small lists */
		if (ring_list_getsize(pList) <= RING_LIST_MAXSIZEWITHOUTLISTCACHE) {
			if (nIndex == 1) {
				return pList->pFirst->pValue;
			} else if (nIndex == ring_list_getsize(pList)) {
				return pList->pLast->pValue;
			} else if (nIndex == 2) {
				return pList->pFirst->pNext->pValue;
			} else if (nIndex == 3) {
				if (ring_list_getsize(pList) == 4) {
					return pList->pLast->pPrev->pValue;
				} else {
					return pList->pFirst->pNext->pNext->pValue;
				}
			} else if (nIndex == 4) {
				if (ring_list_getsize(pList) == 5) {
					return pList->pLast->pPrev->pValue;
				} else {
					return pList->pLast->pPrev->pPrev->pValue;
				}
			} else if (nIndex == 5) {
				return pList->pLast->pPrev->pValue;
			}
		}
		/* Check if we can use the List Cache (We avoid this when using threads) */
		lUseListCache = !((pState != NULL) && (((RingState *)pState)->lUsingThreads == RING_TRUE));
		if (lUseListCache) {
			/* Quickly Get The First or The Last Item */
			if (nIndex == 1) {
				ring_list_setcache_gc(pState, pList, pList->pFirst, nIndex + 1);
				return pList->pFirst->pValue;
			} else if (nIndex == ring_list_getsize(pList)) {
				ring_list_setcache_gc(pState, pList, pList->pLast, nIndex + 1);
				return pList->pLast->pValue;
			}
			/* Quickly get the next item */
			else if ((nIndex == pList->nNextItem) && (pList->pLastItem != NULL)) {
				if (pList->pLastItem->pNext != NULL) {
					pList->pLastItem = pList->pLastItem->pNext;
					pList->nNextItem++;
					return pList->pLastItem->pValue;
				}
			}
			/* Quickly get the current item */
			else if ((nIndex == pList->nNextItem - 1) && (pList->pLastItem != NULL)) {
				return pList->pLastItem->pValue;
			}
			/* Quickly get item after the current item */
			else if ((nIndex > pList->nNextItem) &&
				 ((nIndex - pList->nNextItem) < (pList->nSize - nIndex)) &&
				 (pList->pLastItem != NULL)) {
				pItems = pList->pLastItem;
				for (x = pList->nNextItem - 1; x <= nIndex; x++) {
					if (x == nIndex) {
						ring_list_setcache_gc(pState, pList, pItems, nIndex + 1);
					}
					pItem = pItems->pValue;
					pItems = pItems->pNext;
				}
				return pItem;
			}
			/* Quickly get item before the current item */
			else if ((nIndex < pList->nNextItem) && ((pList->nNextItem - nIndex) < nIndex) &&
				 (pList->pLastItem != NULL)) {
				pItems = pList->pLastItem;
				for (x = pList->nNextItem - 1; x >= nIndex; x--) {
					if (x == nIndex) {
						ring_list_setcache_gc(pState, pList, pItems, nIndex + 1);
					}
					pItem = pItems->pValue;
					pItems = pItems->pPrev;
				}
				return pItem;
			}
		}
		if (nIndex < (pList->nSize - nIndex)) {
			/* Linear Search  From Start */
			pItems = pList->pFirst;
			for (x = 1; x <= nIndex; x++) {
				if (lUseListCache && (x == nIndex)) {
					ring_list_setcache_gc(pState, pList, pItems, nIndex + 1);
				}
				pItem = pItems->pValue;
				pItems = pItems->pNext;
			}
		} else {
			/* Linear search from the last item */
			pItems = pList->pLast;
			for (x = pList->nSize; x >= nIndex; x--) {
				if (lUseListCache && (x == nIndex)) {
					ring_list_setcache_gc(pState, pList, pItems, nIndex + 1);
				}
				pItem = pItems->pValue;
				pItems = pItems->pPrev;
			}
			return pItem;
		}
	}
	return pItem;
}

RING_API void ring_list_deleteitem_gc(void *pState, List *pList, unsigned int nIndex) {
	unsigned int x;
	Items *pItems, *pItemsPrev;
	/* Goto the Item */
	if (nIndex > 0 && nIndex <= ring_list_getsize(pList)) {
		/* Check if we have HashTable */
		if (pList->nHashSubList && nIndex == RING_LISTHASH_KEY && pList->pHashParent != NULL) {
			ring_hashmap_invalidate_gc(pState, pList->pHashParent);
		}
		if (pList->nIsHashMap) {
			ring_hashmap_invalidate_gc(pState, pList);
		}
		/* Quickly get the First Item */
		if (ring_list_getsize(pList) == 1) {
			pItems = pList->pFirst;
			pItemsPrev = NULL;
		}
		/* Quickly Get the Last Item */
		else if (nIndex == ring_list_getsize(pList)) {
			pItems = pList->pLast;
			pItemsPrev = pItems->pPrev;
		}
		/* Linear Search */
		else {
			pItems = pList->pFirst;
			pItemsPrev = NULL;
			for (x = 1; x < nIndex; x++) {
				pItemsPrev = pItems;
				pItems = pItems->pNext;
			}
		}
		/* Delete The Item */
		if (nIndex == 1) {
			pList->pFirst = pItems->pNext;
		}
		if (nIndex == ring_list_getsize(pList)) {
			pList->pLast = pItemsPrev;
		}
		if (pItemsPrev != NULL) {
			pItemsPrev->pNext = pItems->pNext;
		}
		if (pItems != NULL) {
			if (pItems->pNext != NULL) {
				pItems->pNext->pPrev = pItemsPrev;
			}
			pList->nSize = pList->nSize - 1;
			/* Refresh The Cache */
			ring_list_clearcache_gc(pState, pList);
			ring_items_delete_gc(pState, pItems);
		}
	}
}

RING_API unsigned int ring_list_gettype_gc(void *pState, List *pList, unsigned int nIndex) {
	Item *pItem;
	pItem = ring_list_getitem_gc(pState, pList, nIndex);
	if (pItem != NULL) {
		return ring_item_gettype(pItem);
	}
	return RING_FALSE;
}
/* int */

RING_API void ring_list_setint_gc(void *pState, List *pList, unsigned int nIndex, int nNumber) {
	Item *pItem;
	pItem = ring_list_getitem_gc(pState, pList, nIndex);
	ring_item_settype_gc(pState, pItem, ITEMTYPE_NUMBER);
	pItem->data.iNumber = nNumber;
	pItem->nNumberType = ITEM_NUMBERTYPE_INT;
}

RING_API void ring_list_addint_gc(void *pState, List *pList, int x) {
	ring_list_newitem_gc(pState, pList);
	ring_list_setint_gc(pState, pList, ring_list_getsize(pList), x);
}
/* Pointers */

RING_API void ring_list_setpointer_gc(void *pState, List *pList, unsigned int nIndex, void *pValue) {
	Item *pItem;
	pItem = ring_list_getitem_gc(pState, pList, nIndex);
	ring_item_settype_gc(pState, pItem, ITEMTYPE_POINTER);
	pItem->data.pPointer = pValue;
}

RING_API void ring_list_setpointerandtype_gc(void *pState, List *pList, unsigned int nIndex, void *pValue, int nType) {
	Item *pItem;
	ring_list_setpointer_gc(pState, pList, nIndex, pValue);
	pItem = ring_list_getitem_gc(pState, pList, nIndex);
	pItem->nObjectType = nType;
}

RING_API void ring_list_addpointer_gc(void *pState, List *pList, void *pValue) {
	ring_list_newitem_gc(pState, pList);
	ring_list_setpointer_gc(pState, pList, ring_list_getsize(pList), pValue);
}

RING_API void ring_list_addpointerandtype_gc(void *pState, List *pList, void *pValue, int nType) {
	Item *pItem;
	pItem = ring_list_newitem_gc(pState, pList);
	ring_list_setpointer_gc(pState, pList, ring_list_getsize(pList), pValue);
	pItem->nObjectType = nType;
}
/* double */

RING_API void ring_list_setdouble_gc(void *pState, List *pList, unsigned int nIndex, double nNumber) {
	Item *pItem;
	pItem = ring_list_getitem_gc(pState, pList, nIndex);
	ring_item_settype_gc(pState, pItem, ITEMTYPE_NUMBER);
	pItem->data.dNumber = nNumber;
	pItem->nNumberType = ITEM_NUMBERTYPE_DOUBLE;
}

RING_API void ring_list_adddouble_gc(void *pState, List *pList, double x) {
	ring_list_newitem_gc(pState, pList);
	ring_list_setdouble_gc(pState, pList, ring_list_getsize(pList), x);
}
/* String */

RING_API void ring_list_setstring_gc(void *pState, List *pList, unsigned int nIndex, const char *cStr) {
	Item *pItem;
	String *pString;
	pItem = ring_list_getitem_gc(pState, pList, nIndex);
	ring_item_settype_gc(pState, pItem, ITEMTYPE_STRING);
	pString = ring_item_getstring(pItem);
	ring_string_set_gc(pState, pString, cStr);
}

RING_API void ring_list_setstring2_gc(void *pState, List *pList, unsigned int nIndex, const char *cStr,
				      unsigned int nStrSize) {
	Item *pItem;
	String *pString;
	pItem = ring_list_getitem_gc(pState, pList, nIndex);
	ring_item_settype_gc(pState, pItem, ITEMTYPE_STRING);
	pString = ring_item_getstring(pItem);
	ring_string_set2_gc(pState, pString, cStr, nStrSize);
}

RING_API void ring_list_addstring_gc(void *pState, List *pList, const char *cStr) {
	ring_list_newitem_gc(pState, pList);
	ring_list_setstring_gc(pState, pList, ring_list_getsize(pList), cStr);
	if (pList->nHashSubList && ring_list_getsize(pList) == RING_LISTHASH_KEY && pList->pHashParent != NULL &&
	    pList->pHashParent->pHashTable != NULL) {
		ring_hashtable_newpointernocase_gc(pState, pList->pHashParent->pHashTable, cStr, pList);
	}
}

RING_API void ring_list_addstring2_gc(void *pState, List *pList, const char *cStr, unsigned int nStrSize) {
	ring_list_newitem_gc(pState, pList);
	ring_list_setstring2_gc(pState, pList, ring_list_getsize(pList), cStr, nStrSize);
}
/* List */

RING_API List *ring_list_newlist_gc(void *pState, List *pList) {
	Item *pItem;
	List *pSubList;
	pItem = ring_list_newitem_gc(pState, pList);
	ring_item_settype_gc(pState, pItem, ITEMTYPE_LIST);
	pSubList = ring_item_getlist(pItem);
	if (pList->nIsHashMap && pList->pHashTable != NULL) {
		ring_hashmap_attachsublist(pSubList, pList);
	}
	return pSubList;
}

RING_API void ring_list_setlist_gc(void *pState, List *pList, unsigned int nIndex) {
	Item *pItem;
	pItem = ring_list_getitem_gc(pState, pList, nIndex);
	ring_item_settype_gc(pState, pItem, ITEMTYPE_LIST);
}

RING_API List *ring_list_newlistbyptr_gc(void *pState, List *pList, List *pNewList) {
	Item *pItem;
	pItem = ring_list_newitem_gc(pState, pList);
	pItem->nType = ITEMTYPE_LIST;
	pItem->data.pList = pNewList;
	return pNewList;
}

RING_API List *ring_list_getlist_gc(void *pState, List *pList, unsigned int nIndex) {
	Item *pItem;
	List *pList2;
	pItem = ring_list_getitem(pList, nIndex);
	pList2 = ring_item_getlist(pItem);
	return pList2;
}
/* Function Pointers */

RING_API void ring_list_setfuncpointer_gc(void *pState, List *pList, unsigned int nIndex, void (*pFunc)(void *)) {
	Item *pItem;
	pItem = ring_list_getitem_gc(pState, pList, nIndex);
	ring_item_settype_gc(pState, pItem, ITEMTYPE_FUNCPOINTER);
	pItem->data.pFunc = pFunc;
}

RING_API void ring_list_addfuncpointer_gc(void *pState, List *pList, void (*pFunc)(void *)) {
	ring_list_newitem_gc(pState, pList);
	ring_list_setfuncpointer_gc(pState, pList, ring_list_getsize(pList), pFunc);
}

RING_API unsigned int ring_list_isfuncpointer_gc(void *pState, List *pList, unsigned int nIndex) {
	return (ring_list_gettype(pList, nIndex) == ITEMTYPE_FUNCPOINTER);
}
/*
**  Insert Items
**  When you insert item, it will be inserted after nPos
*/

RING_API void ring_list_insertitem_gc(void *pState, List *pList, unsigned int x) {
	Items *pItems, *pPos;
	/* Check for overflow before inserting new item */
	if (ring_list_getsize(pList) == RING_LIST_MAXSIZE) {
		printf(RING_LISTSIZEOVERFLOW);
		exit(RING_EXIT_FAIL);
	}
	/* Check if we have HashTable */
	if (pList->nIsHashMap && pList->pHashTable != NULL) {
		ring_hashmap_invalidate_gc(pState, pList);
	}
	if (x > ring_list_getsize(pList)) {
		return;
	} else if (x == ring_list_getsize(pList)) {
		ring_list_newitem_gc(pState, pList);
		return;
	}
	pItems = ring_items_new_gc(pState);
	/* Insert Item at the first of the list */
	if (x == RING_ZERO) {
		pItems->pNext = pList->pFirst;
		pItems->pPrev = NULL;
		pList->pFirst->pPrev = pItems;
		pList->pFirst = pItems;
		pList->nSize++;
		/* Clear the cache to delete the array of items if it does exist */
		ring_list_clearcache_gc(pState, pList);
		return;
	}
	/*
	**  Get the position
	**  When we get an item, pLastItem will be changed to Items * of that item
	*/
	ring_list_getitem_gc(pState, pList, x);
	pPos = pList->pLastItem;
	if ((pPos == NULL) || (pList->pItemsArray != NULL)) {
		/* This support making list cache optional without having problems here */
		pPos = ring_list_getitemcontainer_gc(pState, pList, x);
	}
	pItems->pNext = pPos->pNext;
	pItems->pNext->pPrev = pItems;
	pItems->pPrev = pPos;
	pPos->pNext = pItems;
	pList->nSize++;
	/* Clear the cache to delete the array of items if it does exist */
	ring_list_clearcache_gc(pState, pList);
}

RING_API void ring_list_insertint_gc(void *pState, List *pList, unsigned int nPos, int x) {
	ring_list_insertitem_gc(pState, pList, nPos);
	ring_list_setint_gc(pState, pList, nPos + 1, x);
}

RING_API void ring_list_insertdouble_gc(void *pState, List *pList, unsigned int nPos, double x) {
	ring_list_insertitem_gc(pState, pList, nPos);
	ring_list_setdouble_gc(pState, pList, nPos + 1, x);
}

RING_API void ring_list_insertpointer_gc(void *pState, List *pList, unsigned int nPos, void *pValue) {
	ring_list_insertitem_gc(pState, pList, nPos);
	ring_list_setpointer_gc(pState, pList, nPos + 1, pValue);
}

RING_API void ring_list_insertstring_gc(void *pState, List *pList, unsigned int nPos, const char *cStr) {
	ring_list_insertitem_gc(pState, pList, nPos);
	ring_list_setstring_gc(pState, pList, nPos + 1, cStr);
}

RING_API void ring_list_insertstring2_gc(void *pState, List *pList, unsigned int nPos, const char *cStr,
					 unsigned int nStrSize) {
	ring_list_insertitem_gc(pState, pList, nPos);
	ring_list_setstring2_gc(pState, pList, nPos + 1, cStr, nStrSize);
}

RING_API void ring_list_insertfuncpointer_gc(void *pState, List *pList, unsigned int nPos, void (*pFunc)(void *)) {
	ring_list_insertitem_gc(pState, pList, nPos);
	ring_list_setfuncpointer_gc(pState, pList, nPos + 1, pFunc);
}

RING_API List *ring_list_insertlist_gc(void *pState, List *pList, unsigned int nPos) {
	Item *pItem;
	List *pList2;
	ring_list_insertitem_gc(pState, pList, nPos);
	pItem = ring_list_getitem_gc(pState, pList, nPos + 1);
	ring_item_settype_gc(pState, pItem, ITEMTYPE_LIST);
	pList2 = ring_item_getlist(pItem);
	return pList2;
}
/* Is item inside list, support nested Lists */

RING_API unsigned int ring_list_isiteminsidelist_gc(void *pState, List *pList, Item *pItem) {
	unsigned int x;
	Item *pItem2;
	List *pList2;
	for (x = 1; x <= ring_list_getsize(pList); x++) {
		pItem2 = ring_list_getitem_gc(pState, pList, x);
		if (pItem == pItem2) {
			return RING_TRUE;
		}
		if (ring_list_islist(pList, x)) {
			pList2 = ring_item_getlist(pItem2);
			if (ring_list_isiteminsidelist_gc(pState, pList2, pItem)) {
				return RING_TRUE;
			}
		}
	}
	return RING_FALSE;
}
/* Delete item from list using the item pointer */

RING_API unsigned int ring_list_deliteminsidelist_gc(void *pState, List *pList, Item *pItem) {
	unsigned int x;
	Item *pItem2;
	List *pList2;
	for (x = 1; x <= ring_list_getsize(pList); x++) {
		pItem2 = ring_list_getitem_gc(pState, pList, x);
		if (pItem == pItem2) {
			ring_list_deleteitem_gc(pState, pList, x);
			return RING_TRUE;
		}
		if (ring_list_islist(pList, x)) {
			pList2 = ring_item_getlist(pItem2);
			if (ring_list_isiteminsidelist_gc(pState, pList2, pItem)) {
				return RING_TRUE;
			}
		}
	}
	return RING_FALSE;
}
/* Get Items * using item index */

RING_API Items *ring_list_getitemcontainer_gc(void *pState, List *pList, unsigned int nIndex) {
	Items *pItems;
	unsigned int x;
	pItems = NULL;
	if (nIndex > 0 && nIndex <= ring_list_getsize(pList)) {
		/* Get First/Last item */
		if (nIndex == 1) {
			return pList->pFirst;
		} else if (nIndex == ring_list_getsize(pList)) {
			return pList->pLast;
		}
		pItems = pList->pFirst;
		for (x = 1; x < nIndex; x++) {
			pItems = pItems->pNext;
		}
	}
	return pItems;
}
/* Check Items */

RING_API unsigned int ring_list_isstring_gc(void *pState, List *pList, unsigned int nIndex) {
	return (ring_list_gettype(pList, nIndex) == ITEMTYPE_STRING);
}

RING_API unsigned int ring_list_isnumber_gc(void *pState, List *pList, unsigned int nIndex) {
	return (ring_list_gettype(pList, nIndex) == ITEMTYPE_NUMBER);
}

RING_API unsigned int ring_list_islist_gc(void *pState, List *pList, unsigned int nIndex) {
	return (ring_list_gettype(pList, nIndex) == ITEMTYPE_LIST);
}

RING_API unsigned int ring_list_ispointer_gc(void *pState, List *pList, unsigned int nIndex) {
	return (ring_list_gettype(pList, nIndex) == ITEMTYPE_POINTER);
}
/* Linear Search */

RING_API unsigned int ring_list_findstring_gc(void *pState, List *pList, const char *cStr, unsigned int nColumn) {
	unsigned int x, nCount;
	List *pList2;
	nCount = ring_list_getsize(pList);
	/* Find Item */
	if (nCount > 0) {
		if (nColumn == 0) {
			for (x = 1; x <= nCount; x++) {
				if (ring_list_isstring(pList, x)) {
					if (strcmp(cStr, ring_list_getstring(pList, x)) == 0) {
						return x;
					}
				}
			}
		} else {
			for (x = 1; x <= nCount; x++) {
				if (ring_list_islist(pList, x) == 0) {
					continue;
				}
				pList2 = ring_list_getlist(pList, x);
				if (ring_list_getsize(pList2) < nColumn) {
					return RING_LISTERROR_COLUMNNOTFOUND;
				}
				if (ring_list_isstring(pList2, nColumn)) {
					if (strcmp(cStr, ring_list_getstring(pList2, nColumn)) == 0) {
						return x;
					}
				}
			}
		}
	}
	return RING_FALSE;
}

RING_API unsigned int ring_list_finddouble_gc(void *pState, List *pList, double nNum1, unsigned int nColumn) {
	unsigned int x, nCount;
	List *pList2;
	nCount = ring_list_getsize(pList);
	/* Find Item */
	if (nCount > 0) {
		if (nColumn == 0) {
			for (x = 1; x <= nCount; x++) {
				if (ring_list_isdouble(pList, x)) {
					if (ring_list_getdouble(pList, x) == nNum1) {
						return x;
					}
				}
			}
		} else {
			for (x = 1; x <= nCount; x++) {
				if (ring_list_islist(pList, x) == 0) {
					continue;
				}
				pList2 = ring_list_getlist(pList, x);
				if (ring_list_getsize(pList2) < nColumn) {
					return RING_LISTERROR_COLUMNNOTFOUND;
				}
				if (ring_list_isdouble(pList2, nColumn)) {
					if (ring_list_getdouble(pList2, nColumn) == nNum1) {
						return x;
					}
				}
			}
		}
	}
	return RING_FALSE;
}

RING_API unsigned int ring_list_findpointer_gc(void *pState, List *pList, void *pPointer) {
	unsigned int x;
	for (x = 1; x <= ring_list_getsize(pList); x++) {
		if (ring_list_ispointer(pList, x)) {
			if (ring_list_getpointer(pList, x) == pPointer) {
				return x;
			}
		}
	}
	return RING_FALSE;
}

RING_API unsigned int ring_list_findlistref_gc(void *pState, List *pList, List *pValue, unsigned int nColumn) {
	unsigned int x, nCount;
	List *pList2, *pList3;
	nCount = ring_list_getsize(pList);
	/* Find Item */
	if (nCount > 0) {
		if (nColumn == 0) {
			for (x = 1; x <= nCount; x++) {
				if (ring_list_islist(pList, x)) {
					pList2 = ring_list_getlist(pList, x);
					if (pList2 == pValue) {
						return x;
					}
				}
			}
		} else {
			for (x = 1; x <= nCount; x++) {
				if (ring_list_islist(pList, x) == 0) {
					continue;
				}
				pList2 = ring_list_getlist(pList, x);
				if (ring_list_islist(pList2, nColumn)) {
					pList3 = ring_list_getlist(pList2, nColumn);
					if (pList3 == pValue) {
						return x;
					}
				}
			}
		}
	}
	return RING_FALSE;
}
/* Sort (QuickSort) and Binary Search */

void ring_list_general_swaplong(long *a, long *b) {
	long t;
	t = *a;
	*a = *b;
	*b = t;
}

long ring_list_general_partitionnum(double *keys, long *idx, long low, long high) {
	double pivot;
	long i, j;
	pivot = keys[idx[high]];
	i = low - 1;
	for (j = low; j <= high - 1; j++) {
		if (keys[idx[j]] <= pivot) {
			i++;
			ring_list_general_swaplong(&idx[i], &idx[j]);
		}
	}
	ring_list_general_swaplong(&idx[i + 1], &idx[high]);
	return i + 1;
}

long ring_list_general_partitionstr(char **keys, long *idx, long low, long high) {
	const char *pivot;
	const char *cur;
	long i, j;
	pivot = keys[idx[high]];
	i = low - 1;
	for (j = low; j <= high - 1; j++) {
		cur = keys[idx[j]];
		if (strcmp(cur, pivot) <= 0) {
			i++;
			ring_list_general_swaplong(&idx[i], &idx[j]);
		}
	}
	ring_list_general_swaplong(&idx[i + 1], &idx[high]);
	return i + 1;
}

void ring_list_general_quicksortnum(double *keys, long *idx, long low, long high) {
	long pi;
	while (low < high) {
		pi = ring_list_general_partitionnum(keys, idx, low, high);
		if (pi - low < high - pi) {
			ring_list_general_quicksortnum(keys, idx, low, pi - 1);
			low = pi + 1;
		} else {
			ring_list_general_quicksortnum(keys, idx, pi + 1, high);
			high = pi - 1;
		}
	}
}

void ring_list_general_quicksortstr(char **keys, long *idx, long low, long high) {
	long pi;
	while (low < high) {
		pi = ring_list_general_partitionstr(keys, idx, low, high);
		if (pi - low < high - pi) {
			ring_list_general_quicksortstr(keys, idx, low, pi - 1);
			low = pi + 1;
		} else {
			ring_list_general_quicksortstr(keys, idx, pi + 1, high);
			high = pi - 1;
		}
	}
}

RING_API void ring_list_sortnum_gc(void *pState, List *pList, long low, long high, unsigned int nColumn,
				   const char *cAttribute) {
	List *pList2, *pList3;
	double *keys;
	long *idx;
	long i, count;
	count = ring_list_getsize(pList);
	if (count <= 1) {
		return;
	}
	/* Extract all keys once */
	keys = (double *)ring_state_malloc(pState, count * sizeof(double));
	idx = (long *)ring_state_malloc(pState, count * sizeof(long));
	;
	for (i = 0; i < count; i++) {
		keys[i] = ring_list_getdoublecolumn_gc(pState, pList, i + 1, nColumn, cAttribute);
		idx[i] = i;
	}
	/* Sort index array */
	ring_list_general_quicksortnum(keys, idx, 0, count - 1);
	if (nColumn != 0) {
		ring_list_genarray_gc(pState, pList);
	}
	pList2 = ring_list_new_gc(pState, 0);
	for (i = 0; i < count; i++) {
		if (nColumn == 0) {
			ring_list_setdouble_gc(pState, pList, i + 1, keys[idx[i]]);
		} else {
			pList3 = ring_list_newlist_gc(pState, pList2);
			ring_list_swaptwolists_gc(pState, pList3, ring_list_getlist(pList, idx[i] + 1));
		}
	}
	if (nColumn != 0) {
		ring_list_swaptwolists_gc(pState, pList, pList2);
	}
	ring_list_delete_gc(pState, pList2);
	ring_state_free(pState, keys);
	ring_state_free(pState, idx);
}

RING_API void ring_list_sortstr_gc(void *pState, List *pList, long low, long high, unsigned int nColumn,
				   const char *cAttribute) {
	List *pList2, *pList3;
	char **keys;
	long *idx;
	unsigned int *sizes;
	long i, count;
	count = ring_list_getsize(pList);
	if (count <= 1) {
		return;
	}
	/* Extract all string keys once */
	keys = (char **)ring_state_malloc(pState, count * sizeof(char *));
	idx = (long *)ring_state_malloc(pState, count * sizeof(long));
	;
	sizes = (unsigned int *)ring_state_malloc(pState, count * sizeof(unsigned int));
	for (i = 0; i < count; i++) {
		if (nColumn == RING_ZERO) {
			if (ring_list_isstring_gc(pState, pList, i + 1)) {
				sizes[i] = ring_list_getstringsize_gc(pState, pList, i + 1);
			} else {
				sizes[i] = RING_ZERO;
			}
			keys[i] = (char *)ring_state_malloc(pState, sizes[i] + 1);
			memcpy(keys[i], ring_list_getstringcolumn_gc(pState, pList, i + 1, nColumn, cAttribute),
			       sizes[i]);
			keys[i][sizes[i]] = '\0';
		} else {
			sizes[i] = RING_ZERO;
			keys[i] = ring_string_strdup_gc(
			    pState, ring_list_getstringcolumn_gc(pState, pList, i + 1, nColumn, cAttribute));
		}
		idx[i] = i;
	}
	/* Sort index array */
	ring_list_general_quicksortstr(keys, idx, 0, count - 1);
	if (nColumn != 0) {
		ring_list_genarray_gc(pState, pList);
	}
	pList2 = ring_list_new_gc(pState, 0);
	for (i = 0; i < count; i++) {
		if (nColumn == 0) {
			ring_list_setstring2_gc(pState, pList, i + 1, keys[idx[i]], sizes[idx[i]]);
		} else {
			pList3 = ring_list_newlist_gc(pState, pList2);
			ring_list_swaptwolists_gc(pState, pList3, ring_list_getlist(pList, idx[i] + 1));
		}
	}
	if (nColumn != 0) {
		ring_list_swaptwolists_gc(pState, pList, pList2);
	}
	ring_list_delete_gc(pState, pList2);
	/* Free duplicated strings */
	for (i = 0; i < count; i++) {
		ring_state_free(pState, keys[i]);
	}
	ring_state_free(pState, keys);
	ring_state_free(pState, idx);
	ring_state_free(pState, sizes);
}

RING_API unsigned int ring_list_binarysearchnum_gc(void *pState, List *pList, double nNum1, unsigned int nColumn,
						   const char *cAttribute) {
	unsigned int nFirst, nMid, nLast;
	double nRes;
	nFirst = 1;
	nLast = ring_list_getsize(pList);
	while (nFirst <= nLast) {
		nMid = (nFirst + nLast) / 2;
		nRes = ring_list_getdoublecolumn_gc(pState, pList, nMid, nColumn, cAttribute);
		if (nRes == nNum1) {
			return nMid;
		} else if (nRes < nNum1) {
			nFirst = nMid + 1;
		} else {
			nLast = nMid - 1;
		}
	}
	return RING_FALSE;
}

RING_API unsigned int ring_list_binarysearchstr_gc(void *pState, List *pList, const char *cFind, unsigned int nColumn,
						   const char *cAttribute) {
	unsigned int nFirst, nMid, nLast;
	int nRes;
	nFirst = 1;
	nLast = ring_list_getsize(pList);
	while (nFirst <= nLast) {
		nMid = (nFirst + nLast) / 2;
		nRes = strcmp(ring_list_getstringcolumn_gc(pState, pList, nMid, nColumn, cAttribute), cFind);
		if (nRes == 0) {
			return nMid;
		} else if (nRes < 0) {
			nFirst = nMid + 1;
		} else {
			nLast = nMid - 1;
		}
	}
	return RING_FALSE;
}

RING_API void ring_list_swap_gc(void *pState, List *pList, unsigned int x, unsigned int y) {
	Items *pItems, *pItems2;
	Item vItem;
	unsigned int nRefCount1, nRefCount2;
	memcpy(&vItem, ring_list_getitem_gc(pState, pList, x), sizeof(Item));
	pItems = ring_list_getitemcontainer_gc(pState, pList, x);
	pItems2 = ring_list_getitemcontainer_gc(pState, pList, y);
	nRefCount1 = pItems->pValue->nGCReferenceCount;
	nRefCount2 = pItems2->pValue->nGCReferenceCount;
	memcpy(pItems->pValue, pItems2->pValue, sizeof(Item));
	memcpy(pItems2->pValue, &vItem, sizeof(Item));
	pItems->pValue->nGCReferenceCount = nRefCount1;
	pItems2->pValue->nGCReferenceCount = nRefCount2;
}
/* List Items to Array */

RING_API void ring_list_genarray_gc(void *pState, List *pList) {
	unsigned int x;
	Item **pArray;
	Items *pItems;
	if (pList->pItemsArray != NULL) {
		ring_state_free(pState, pList->pItemsArray);
		pList->pItemsArray = NULL;
	}
	if (ring_list_getsize(pList) == 0) {
		return;
	}
	/*
	**  Here we  don't use ring_list_getitem
	**  Because ring_list_getitem() use/update Cache
	*/
	pArray = (Item **)ring_state_malloc(pState, ring_list_getsize(pList) * sizeof(Item *));
	pItems = pList->pFirst;
	for (x = 0; x < ring_list_getsize(pList); x++) {
		pArray[x] = pItems->pValue;
		pItems = pItems->pNext;
	}
	pList->pItemsArray = pArray;
}

RING_API void ring_list_deletearray_gc(void *pState, List *pList) {
	if (pList->pItemsArray != NULL) {
		ring_state_free(pState, pList->pItemsArray);
		pList->pItemsArray = NULL;
	}
}
/* List Items to HashTable */

RING_API void ring_list_genhashtable_gc(void *pState, List *pList) {
	unsigned int x;
	if (pList->pHashTable != NULL) {
		pList->pHashTable = ring_hashtable_delete_gc(pState, pList->pHashTable);
	}
	pList->pHashTable = ring_hashtable_new_gc(pState);
	for (x = 1; x <= ring_list_getsize(pList); x++) {
		if (ring_list_isstring(pList, x)) {
			ring_hashtable_newnumber_gc(pState, pList->pHashTable, ring_list_getstring(pList, x), x);
		}
	}
}

RING_API void ring_list_genhashtable2_gc(void *pState, List *pList) {
	unsigned int x;
	List *pList2;
	/* This Func. Take list of lists , the first item of the sub list is a string (key) */
	if (pList->pHashTable != NULL) {
		pList->pHashTable = ring_hashtable_delete_gc(pState, pList->pHashTable);
	}
	pList->pHashTable = ring_hashtable_new_gc(pState);
	for (x = 1; x <= ring_list_getsize(pList); x++) {
		if (ring_list_islist(pList, x)) {
			pList2 = ring_list_getlist(pList, x);
			if ((ring_list_getsize(pList2) >= RING_LIST_KEYINDEX) &&
			    (ring_list_isstring(pList2, RING_LIST_KEYINDEX))) {
				ring_hashtable_newpointer_gc(pState, pList->pHashTable,
							     ring_list_getstring(pList2, RING_LIST_KEYINDEX), pList2);
			}
		}
	}
}
/* Swap two lists */

RING_API void ring_list_swaptwolists_gc(void *pState, List *pList1, List *pList2) {
	struct Items *pItems;
	struct Item **pItemsArray;
	struct HashTable *pHashTable;
	struct ListBlocks *pBlocks;
	unsigned int nValue;
	unsigned char nIsHashMap;
	/* Swap the List items but each list keeps it's identity (HashParent, GC Data) */
	pItems = pList1->pFirst;
	pList1->pFirst = pList2->pFirst;
	pList2->pFirst = pItems;
	pItems = pList1->pLast;
	pList1->pLast = pList2->pLast;
	pList2->pLast = pItems;
	pItems = pList1->pLastItem;
	pList1->pLastItem = pList2->pLastItem;
	pList2->pLastItem = pItems;
	pItemsArray = pList1->pItemsArray;
	pList1->pItemsArray = pList2->pItemsArray;
	pList2->pItemsArray = pItemsArray;
	pHashTable = pList1->pHashTable;
	pList1->pHashTable = pList2->pHashTable;
	pList2->pHashTable = pHashTable;
	pBlocks = pList1->pBlocks;
	pList1->pBlocks = pList2->pBlocks;
	pList2->pBlocks = pBlocks;
	nValue = pList1->nNextItem;
	pList1->nNextItem = pList2->nNextItem;
	pList2->nNextItem = nValue;
	nValue = pList1->nSize;
	pList1->nSize = pList2->nSize;
	pList2->nSize = nValue;
	nIsHashMap = pList1->nIsHashMap;
	pList1->nIsHashMap = pList2->nIsHashMap;
	pList2->nIsHashMap = nIsHashMap;
	nValue = pList1->vGC.lCopyByRef;
	pList1->vGC.lCopyByRef = pList2->vGC.lCopyByRef;
	pList2->vGC.lCopyByRef = nValue;
}
/* Define functions without State Pointer */

RING_API List *ring_list_new(unsigned int nSize) { return ring_list_new_gc(NULL, nSize); }

RING_API void ring_list_genarray(List *pList) { ring_list_genarray_gc(NULL, pList); }

RING_API List *ring_list_delete(List *pList) { return ring_list_delete_gc(NULL, pList); }

RING_API void ring_list_deletearray(List *pList) { ring_list_deletearray_gc(NULL, pList); }

RING_API void ring_list_newitem(List *pList) { ring_list_newitem_gc(NULL, pList); }

RING_API void ring_list_deleteitem(List *pList, unsigned int nIndex) { ring_list_deleteitem_gc(NULL, pList, nIndex); }

RING_API Item *ring_list_getitem(List *pList, unsigned int nIndex) { return ring_list_getitem_gc(NULL, pList, nIndex); }

RING_API unsigned int ring_list_gettype(List *pList, unsigned int nIndex) {
	return ring_list_gettype_gc(NULL, pList, nIndex);
}
/* int */

RING_API void ring_list_setint(List *pList, unsigned int nIndex, int nNumber) {
	ring_list_setint_gc(NULL, pList, nIndex, nNumber);
}

RING_API void ring_list_addint(List *pList, int x) { ring_list_addint_gc(NULL, pList, x); }
/* Pointers */

RING_API void ring_list_setpointer(List *pList, unsigned int nIndex, void *pValue) {
	ring_list_setpointer_gc(NULL, pList, nIndex, pValue);
}

RING_API void ring_list_addpointer(List *pList, void *pValue) { ring_list_addpointer_gc(NULL, pList, pValue); }
/* Function Pointers */

RING_API void ring_list_setfuncpointer(List *pList, unsigned int nIndex, void (*pFunc)(void *)) {
	ring_list_setfuncpointer_gc(NULL, pList, nIndex, pFunc);
}

RING_API void ring_list_addfuncpointer(List *pList, void (*pFunc)(void *)) {
	ring_list_addfuncpointer_gc(NULL, pList, pFunc);
}

RING_API unsigned int ring_list_isfuncpointer(List *pList, unsigned int nIndex) {
	return ring_list_isfuncpointer_gc(NULL, pList, nIndex);
}
/* double */

RING_API void ring_list_setdouble(List *pList, unsigned int nIndex, double nNumber) {
	ring_list_setdouble_gc(NULL, pList, nIndex, nNumber);
}

RING_API void ring_list_adddouble(List *pList, double x) { ring_list_adddouble_gc(NULL, pList, x); }
/* String */

RING_API void ring_list_setstring(List *pList, unsigned int nIndex, const char *cStr) {
	ring_list_setstring_gc(NULL, pList, nIndex, cStr);
}

RING_API void ring_list_setstring2(List *pList, unsigned int nIndex, const char *cStr, unsigned int nStrSize) {
	ring_list_setstring2_gc(NULL, pList, nIndex, cStr, nStrSize);
}

RING_API void ring_list_addstring(List *pList, const char *cStr) { ring_list_addstring_gc(NULL, pList, cStr); }

RING_API void ring_list_addstring2(List *pList, const char *cStr, unsigned int nStrSize) {
	ring_list_addstring2_gc(NULL, pList, cStr, nStrSize);
}
/* List */

RING_API List *ring_list_newlist(List *pList) { return ring_list_newlist_gc(NULL, pList); }

RING_API void ring_list_setlist(List *pList, unsigned int nIndex) { ring_list_setlist_gc(NULL, pList, nIndex); }

RING_API void ring_list_copy(List *pNewList, List *pList) { ring_list_copy_gc(NULL, pNewList, pList); }

RING_API void ring_list_deleteallitems(List *pList) { ring_list_deleteallitems_gc(NULL, pList); }

RING_API List *ring_list_getlist(List *pList, unsigned int nIndex) { return ring_list_getlist_gc(NULL, pList, nIndex); }
/* Check Items */

RING_API unsigned int ring_list_isstring(List *pList, unsigned int nIndex) {
	return ring_list_isstring_gc(NULL, pList, nIndex);
}

RING_API unsigned int ring_list_isnumber(List *pList, unsigned int nIndex) {
	return ring_list_isnumber_gc(NULL, pList, nIndex);
}

RING_API unsigned int ring_list_islist(List *pList, unsigned int nIndex) {
	return ring_list_islist_gc(NULL, pList, nIndex);
}

RING_API unsigned int ring_list_ispointer(List *pList, unsigned int nIndex) {
	return ring_list_ispointer_gc(NULL, pList, nIndex);
}
/* Insert Items */

RING_API void ring_list_insertitem(List *pList, unsigned int x) { ring_list_insertitem_gc(NULL, pList, x); }

RING_API void ring_list_insertint(List *pList, unsigned int nPos, int x) {
	ring_list_insertint_gc(NULL, pList, nPos, x);
}

RING_API void ring_list_insertdouble(List *pList, unsigned int nPos, double x) {
	ring_list_insertdouble_gc(NULL, pList, nPos, x);
}

RING_API void ring_list_insertpointer(List *pList, unsigned int nPos, void *pValue) {
	ring_list_insertpointer_gc(NULL, pList, nPos, pValue);
}

RING_API void ring_list_insertstring(List *pList, unsigned int nPos, const char *cStr) {
	ring_list_insertstring_gc(NULL, pList, nPos, cStr);
}

RING_API void ring_list_insertstring2(List *pList, unsigned int nPos, const char *cStr, unsigned int nStrSize) {
	ring_list_insertstring2_gc(NULL, pList, nPos, cStr, nStrSize);
}

RING_API void ring_list_insertfuncpointer(List *pList, unsigned int nPos, void (*pFunc)(void *)) {
	ring_list_insertfuncpointer_gc(NULL, pList, nPos, pFunc);
}

RING_API List *ring_list_insertlist(List *pList, unsigned int nPos) {
	return ring_list_insertlist_gc(NULL, pList, nPos);
}

RING_API void ring_list_sortstr(List *pList, unsigned int low, unsigned int high, unsigned int nColumn,
				const char *cAttribute) {
	ring_list_sortstr_gc(NULL, pList, low, high, nColumn, cAttribute);
}
/* List Items to HashTable */

RING_API void ring_list_genhashtable(List *pList) { ring_list_genhashtable_gc(NULL, pList); }

RING_API void ring_list_genhashtable2(List *pList) { ring_list_genhashtable2_gc(NULL, pList); }

RING_API unsigned int ring_list_findstring(List *pList, const char *cStr, unsigned int nColumn) {
	return ring_list_findstring_gc(NULL, pList, cStr, nColumn);
}

RING_API unsigned int ring_list_finddouble(List *pList, double nNum1, unsigned int nColumn) {
	return ring_list_finddouble_gc(NULL, pList, nNum1, nColumn);
}

RING_API unsigned int ring_list_findpointer(List *pList, void *pPointer) {
	return ring_list_findpointer_gc(NULL, pList, pPointer);
}

RING_API void ring_list_swap(List *pList, unsigned int x, unsigned int y) { ring_list_swap_gc(NULL, pList, x, y); }
/* Swap two lists */

RING_API void ring_list_swaptwolists(List *pList1, List *pList2) { ring_list_swaptwolists_gc(NULL, pList1, pList2); }
/* List Functions that know about using Lists for Ring Objects & C Pointers */

RING_API unsigned int ring_list_findinlistofobjs_gc(void *pState, List *pList, int nType, double nNum1,
						    const char *cStr, List *pValue, unsigned int nColumn,
						    char *cAttribute) {
	unsigned int x, nCount, nPos;
	List *pList2;
	nCount = ring_list_getsize(pList);
	ring_general_lower(cAttribute);
	/* Find Item */
	if ((nCount > 0) && (nColumn > 0)) {
		for (x = 1; x <= nCount; x++) {
			if (ring_list_islist(pList, x) == 0) {
				continue;
			}
			pList2 = ring_list_getlist(pList, x);
			if (nColumn > 1) {
				if (ring_list_islist(pList2, nColumn)) {
					pList2 = ring_list_getlist(pList2, nColumn);
				} else {
					continue;
				}
			}
			if (ring_list_isobject(pList2) == 0) {
				continue;
			}
			nPos = RING_VARS_FINDBYNAME(RING_OBJECT_GETOBJECTDATA(pList2), cAttribute);
			if (nPos == 0) {
				return RING_LISTERROR_PROPERTYNOTFOUND;
			}
			pList2 = RING_OBJECT_GETOBJECTDATA(pList2);
			pList2 = ring_list_getlist(pList2, nPos);
			if (nType == RING_LISTOFOBJS_FINDSTRING) {
				if (RING_VAR_ISSTRING(pList2)) {
					if (strcmp(cStr, RING_VAR_GETSTRING(pList2)) == 0) {
						return x;
					}
				}
			} else if (nType == RING_LISTOFOBJS_FINDNUMBER) {
				if (RING_VAR_ISNUMBER(pList2)) {
					if (RING_VAR_GETNUMBER(pList2) == nNum1) {
						return x;
					}
				}
			} else if (nType == RING_LISTOFOBJS_FINDCPOINTER) {
				if (RING_VAR_ISLIST(pList2)) {
					if (ring_list_iscpointerlist(RING_VAR_GETLIST(pList2))) {
						if (ring_list_cpointercmp(RING_VAR_GETLIST(pList2), pValue)) {
							return x;
						}
					}
				}
			} else if (nType == RING_LISTOFOBJS_FINDLISTREF) {
				if (RING_VAR_ISLIST(pList2)) {
					if (RING_VAR_GETLIST(pList2) == pValue) {
						return x;
					}
				}
			}
		}
	}
	return RING_FALSE;
}

RING_API unsigned int ring_list_findcpointer_gc(void *pState, List *pList, List *pValue, unsigned int nColumn) {
	unsigned int x, nCount;
	List *pList2, *pList3;
	nCount = ring_list_getsize(pList);
	/* Find Item */
	if (nCount > 0) {
		if (nColumn == 0) {
			for (x = 1; x <= nCount; x++) {
				if (ring_list_islist(pList, x)) {
					pList2 = ring_list_getlist(pList, x);
					if (ring_list_iscpointerlist(pList2)) {
						if (ring_list_cpointercmp(pList2, pValue)) {
							return x;
						}
					}
				}
			}
		} else {
			for (x = 1; x <= nCount; x++) {
				if (ring_list_islist(pList, x) == 0) {
					continue;
				}
				pList2 = ring_list_getlist(pList, x);
				if (ring_list_islist(pList2, nColumn)) {
					pList3 = ring_list_getlist(pList2, nColumn);
					if (ring_list_cpointercmp(pList3, pValue)) {
						return x;
					}
				}
			}
		}
	}
	return RING_FALSE;
}

RING_API double ring_list_getdoublecolumn_gc(void *pState, List *pList, unsigned int nIndex, unsigned int nColumn,
					     const char *cAttribute) {
	unsigned int nPos;
	if (nColumn == 0) {
		if (!ring_list_isnumber_gc(pState, pList, nIndex)) {
			return RING_ZEROF;
		}
		return ring_list_getdouble(pList, nIndex);
	}
	if (!ring_list_islist_gc(pState, pList, nIndex)) {
		return RING_ZEROF;
	}
	if (strcmp(cAttribute, RING_CSTR_EMPTY) == 0) {
		pList = ring_list_getlist(pList, nIndex);
		if ((nColumn > ring_list_getsize(pList)) || !ring_list_isnumber_gc(pState, pList, nColumn)) {
			return RING_ZEROF;
		}
		return ring_list_getdouble(pList, nColumn);
	}
	pList = ring_list_getlist(pList, nIndex);
	if (nColumn > 1) {
		if ((nColumn > ring_list_getsize(pList)) || !ring_list_islist_gc(pState, pList, nColumn)) {
			return RING_ZEROF;
		}
		pList = ring_list_getlist(pList, nColumn);
	}
	if (ring_list_isobject(pList)) {
		nPos = RING_VARS_FINDBYNAME(RING_OBJECT_GETOBJECTDATA(pList), cAttribute);
		if (nPos == RING_ZERO) {
			return RING_ZEROF;
		}
		pList = RING_OBJECT_GETOBJECTDATA(pList);
		pList = ring_list_getlist(pList, nPos);
		if (RING_VAR_ISNUMBER(pList)) {
			return RING_VAR_GETNUMBER(pList);
		}
	}
	return RING_ZEROF;
}

RING_API const char *ring_list_getstringcolumn_gc(void *pState, List *pList, unsigned int nIndex, unsigned int nColumn,
						  const char *cAttribute) {
	unsigned int nPos;
	if (nColumn == 0) {
		if (!ring_list_isstring_gc(pState, pList, nIndex)) {
			return RING_CSTR_EMPTY;
		}
		return ring_list_getstring(pList, nIndex);
	}
	if (!ring_list_islist_gc(pState, pList, nIndex)) {
		return RING_CSTR_EMPTY;
	}
	if (strcmp(cAttribute, RING_CSTR_EMPTY) == 0) {
		pList = ring_list_getlist(pList, nIndex);
		if ((nColumn > ring_list_getsize(pList)) || !ring_list_isstring_gc(pState, pList, nColumn)) {
			return RING_CSTR_EMPTY;
		}
		return ring_list_getstring(pList, nColumn);
	}
	pList = ring_list_getlist(pList, nIndex);
	if (nColumn > 1) {
		if ((nColumn > ring_list_getsize(pList)) || !ring_list_islist_gc(pState, pList, nColumn)) {
			return RING_CSTR_EMPTY;
		}
		pList = ring_list_getlist(pList, nColumn);
	}
	if (ring_list_isobject(pList)) {
		nPos = RING_VARS_FINDBYNAME(RING_OBJECT_GETOBJECTDATA(pList), cAttribute);
		if (nPos == 0) {
			return RING_CSTR_EMPTY;
		}
		pList = RING_OBJECT_GETOBJECTDATA(pList);
		pList = ring_list_getlist(pList, nPos);
		if (RING_VAR_ISSTRING(pList)) {
			return RING_VAR_GETSTRING(pList);
		}
	}
	return RING_CSTR_EMPTY;
}

RING_API void ring_list_setstringcolumn_gc(void *pState, List *pList, unsigned int nIndex, unsigned int nColumn,
					   const char *cAttribute, const char *cValue) {
	unsigned int nPos;
	if (nColumn == 0) {
		ring_list_setstring_gc(pState, pList, nIndex, cValue);
	} else {
		if (strcmp(cAttribute, RING_CSTR_EMPTY) == 0) {
			ring_list_setstring_gc(pState, ring_list_getlist(pList, nIndex), nColumn, cValue);
		} else {
			pList = ring_list_getlist(pList, nIndex);
			if (nColumn > 1) {
				pList = ring_list_getlist(pList, nColumn);
			}
			if (ring_list_isobject(pList)) {
				nPos = RING_VARS_FINDBYNAME(RING_OBJECT_GETOBJECTDATA(pList), cAttribute);
				pList = RING_OBJECT_GETOBJECTDATA(pList);
				pList = ring_list_getlist(pList, nPos);
				if (RING_VAR_ISSTRING(pList)) {
					RING_VAR_SETSTRING_GC(pState, pList, cValue);
				}
			}
		}
	}
}

RING_API void ring_list_addcustomringpointer_gc(void *pState, List *pList, void *pValue,
						void (*pFreeFunc)(void *, void *)) {
	Item *pItem;
	ring_list_addpointer_gc(pState, pList, pValue);
	pItem = ring_list_getitem_gc(pState, pList, ring_list_getsize(pList));
	ring_vm_gc_setfreefunc(pItem, pFreeFunc);
}

RING_API void ring_list_addringpointer_gc(void *pState, List *pList, void *pValue) {
	ring_list_addcustomringpointer_gc(pState, pList, pValue, ring_state_free);
}

RING_API void ring_list_addcpointer_gc(void *pState, List *pList, void *pGeneral, const char *cType) {
	List *pList2;
	/* create sub list */
	pList2 = ring_list_newlist_gc(pState, pList);
	/* The variable value will be a list contains the pointer */
	ring_list_addpointer_gc(pState, pList2, pGeneral);
	/* Add the pointer type */
	ring_list_addstring_gc(pState, pList2, cType);
	/* Add the status number ( 0 = Not Copied , 1 = Copied  2 = Not Assigned yet) */
	ring_list_addint_gc(pState, pList2, RING_CPOINTERSTATUS_NOTASSIGNED);
}

RING_API void ring_list_print_gc(void *pState, List *pList) { ring_list_print2_gc(pState, pList, RING_DECIMALS); }

RING_API void ring_list_print2_gc(void *pState, List *pList, unsigned int nDecimals) {
	unsigned int x, t, nSize;
	double y;
	const char *cStr;
	List *pList2;
	char cString[RING_MEDIUMBUF];
	/* Print Items */
	for (x = 1; x <= ring_list_getsize(pList); x++) {
		if (ring_list_isstring(pList, x)) {
			cStr = ring_list_getstring(pList, x);
			nSize = ring_list_getstringsize(pList, x);
			for (t = 0; t < nSize; t++) {
				printf("%c", cStr[t]);
			}
			printf("\n");
		} else if (ring_list_isnumber(pList, x)) {
			if (ring_list_isdouble(pList, x)) {
				y = ring_list_getdouble(pList, x);
				ring_general_numtostring(y, cString, nDecimals);
				printf("%s\n", cString);
			} else if (ring_list_isint(pList, x)) {
				printf("%d\n", ring_list_getint(pList, x));
			}
		} else if (ring_list_islist(pList, x)) {
			pList2 = ring_list_getlist(pList, x);
			if (ring_list_isobject(pList2)) {
				ring_list_printobj(pList2, nDecimals);
			} else {
				if (ring_list_isref_gc(pState, pList2)) {
					printf("[...] (RC:%d)\n", ring_list_getrefcount_gc(pState, pList2));
				} else {
					ring_list_print2(pList2, nDecimals);
				}
			}
		} else if (ring_list_ispointer(pList, x)) {
			printf("%p\n", ring_list_getpointer(pList, x));
		} else if (ring_list_isfuncpointer(pList, x)) {
			printf("%p\n", ring_list_getfuncpointer(pList, x));
		}
	}
}

RING_API void ring_list_printobj_gc(void *pState, List *pList, unsigned int nDecimals) {
	List *pList2, *pList3;
	unsigned int x;
	char cStr[RING_MEDIUMBUF];
	pList = RING_OBJECT_GETOBJECTDATA(pList);
	for (x = 3; x <= ring_list_getsize(pList); x++) {
		pList2 = ring_list_getlist(pList, x);
		printf("%s: ", RING_VAR_GETNAME(pList2));
		if (RING_VAR_ISSTRING(pList2)) {
			printf("%s\n", RING_VAR_GETSTRING(pList2));
		} else if (RING_VAR_ISNUMBER(pList2)) {
			ring_general_numtostring(RING_VAR_GETNUMBER(pList2), cStr, nDecimals);
			printf("%s\n", cStr);
		} else if (RING_VAR_ISLIST(pList2)) {
			pList3 = RING_VAR_GETLIST(pList2);
			if (ring_list_isobject(pList3)) {
				printf("Object...\n");
			} else {
				printf("[This Attribute Contains A List]\n");
			}
		}
	}
}

RING_API unsigned int ring_list_isobject_gc(void *pState, List *pList) { return RING_OBJECT_ISOBJECT(pList); }

RING_API unsigned int ring_list_iscpointerlist_gc(void *pState, List *pList) {
	return ((ring_list_getsize(pList) == RING_CPOINTER_LISTSIZE) &&
		ring_list_ispointer(pList, RING_CPOINTER_POINTER) && ring_list_isstring(pList, RING_CPOINTER_TYPE) &&
		ring_list_isnumber(pList, RING_CPOINTER_STATUS));
}

RING_API unsigned int ring_list_cpointercmp_gc(void *pState, List *pList, List *pList2) {
	return ring_list_getpointer(pList, RING_CPOINTER_POINTER) ==
	       ring_list_getpointer(pList2, RING_CPOINTER_POINTER);
}

RING_API void ring_list_addringpointer(List *pList, void *pValue) { ring_list_addringpointer_gc(NULL, pList, pValue); }

RING_API void ring_list_addcpointer(List *pList, void *pGeneral, const char *cType) {
	ring_list_addcpointer_gc(NULL, pList, pGeneral, cType);
}

RING_API void ring_list_print(List *pList) { ring_list_print_gc(NULL, pList); }

RING_API void ring_list_print2(List *pList, unsigned int nDecimals) { ring_list_print2_gc(NULL, pList, nDecimals); }

RING_API void ring_list_printobj(List *pList, unsigned int nDecimals) { ring_list_printobj_gc(NULL, pList, nDecimals); }

RING_API unsigned int ring_list_isobject(List *pList) { return ring_list_isobject_gc(NULL, pList); }

RING_API unsigned int ring_list_iscpointerlist(List *pList) { return ring_list_iscpointerlist_gc(NULL, pList); }

RING_API unsigned int ring_list_cpointercmp(List *pList, List *pList2) {
	return ring_list_cpointercmp_gc(NULL, pList, pList2);
}
