/* Copyright (c) 2013-2026 Mahmoud Fayed <msfclipper@yahoo.com> */

#include "ring.h"

int ring_parser_start(RingState *pRingState, List *pTokens) {
	Parser *pParser;
	int nResult, nRingActiveFile;
	pParser = ring_parser_new(pRingState, pTokens);
	/* Parse Tokens */
	ring_parser_nexttoken(pParser);
	do {
		nResult = ring_parser_class(pParser);
		if (nResult == 0) {
			ring_parser_error(pParser, RING_CSTR_EMPTY);
			/* Important check to avoid missing the line number counter */
			if (ring_parser_isendline(pParser) == 0) {
				/* Move next trying to avoid the error */
				ring_parser_nexttoken(pParser);
			}
		}
	} while (pParser->nActiveToken != pParser->nTokensCount);
	/* Display Errors Count */
	nRingActiveFile = ring_list_getsize(pParser->pRingState->pRingFilesStack);
	if (pParser->nErrorsCount == 0) {
		ring_parser_delete(pParser);
		return RING_PARSER_OK;
	} else {
		printf("\n%s errors count : %d \n",
		       ring_list_getstring(pParser->pRingState->pRingFilesStack, nRingActiveFile),
		       pParser->nErrorsCount);
	}
	ring_parser_delete(pParser);
	return RING_PARSER_FAIL;
}

Parser *ring_parser_new(RingState *pRingState, List *pTokens) {
	Parser *pParser;
	pParser = (Parser *)ring_state_malloc(pRingState, sizeof(Parser));
	/* Ring State */
	pParser->pRingState = pRingState;
	pParser->pTokens = pTokens;
	pParser->nActiveToken = 0;
	pParser->nTokensCount = ring_list_getsize(pParser->pTokens);
	pParser->nTokenIndex = 0;
	pParser->nLineNumber = 1;
	pParser->nErrorLine = 0;
	pParser->nErrorsCount = 0;
	if (pRingState->pRingGenCode == NULL) {
		pRingState->pRingGenCode = ring_list_new(RING_ZERO);
		pRingState->pRingFunctionsMap = ring_list_new_gc(pRingState, RING_ZERO);
		pRingState->pRingClassesMap = ring_list_new_gc(pRingState, RING_ZERO);
		pRingState->pRingPackagesMap = ring_list_new_gc(pRingState, RING_ZERO);
	}
	pParser->pGenCode = pRingState->pRingGenCode;
	pParser->pFunctionsMap = pRingState->pRingFunctionsMap;
	pParser->pActiveGenCodeList = NULL;
	pParser->lAssignmentFlag = 1;
	pParser->lClassStart = 0;
	pParser->pClassesMap = pRingState->pRingClassesMap;
	pParser->pPackagesMap = pRingState->pRingPackagesMap;
	pParser->nClassMark = 0;
	pParser->lPrivateFlag = 0;
	pParser->nBracesCounter = 0;
	pParser->nParenthesesCounter = 0;
	pParser->nIfCounter = 0;
	pParser->nSwitchCounter = 0;
	pParser->nTryCatchCounter = 0;
	pParser->nDoAgainCounter = 0;
	pParser->lInsertFlag = 0;
	pParser->nInsertCounter = 0;
	pParser->lNewObject = 0;
	pParser->lInitCallOnly = 0;
	pParser->lInitBracesOnly = 0;
	pParser->lAfterCall = 0;
	pParser->lControlStructureExpr = 0;
	pParser->nControlStructureBrace = 0;
	pParser->nFactorCount = 0;
	pParser->lThisOrSelfLoadA = 0;
	pParser->lThisLoadA = 0;
	pParser->lLoopOrExitCommand = 0;
	pParser->lCheckLoopAndExit = 1;
	pParser->nLoopCounter = 0;
	pParser->pForInVars = ring_list_new_gc(pRingState, RING_ZERO);
	pParser->cLastError = NULL;
	return pParser;
}

Parser *ring_parser_delete(Parser *pParser) {
	pParser->pForInVars = ring_list_delete_gc(pParser->pRingState, pParser->pForInVars);
	ring_state_free(pParser->pRingState, pParser);
	return NULL;
}
/* Check Token */

void ring_parser_loadtoken(Parser *pParser) {
	List *pList;
	pList = ring_list_getlist(pParser->pTokens, pParser->nActiveToken);
	pParser->nTokenType = ring_list_getint(pList, RING_SCANNER_TOKENTYPE);
	pParser->cTokenText = ring_list_getstring(pList, RING_SCANNER_TOKENVALUE);
	pParser->nTokenIndex = ring_list_getint(pList, RING_SCANNER_TOKENINDEX);
}

int ring_parser_nexttoken(Parser *pParser) {
	if (pParser->nActiveToken < pParser->nTokensCount) {
		pParser->nActiveToken++;
		ring_parser_loadtoken(pParser);
		return RING_TRUE;
	}
	return RING_FALSE;
}

int ring_parser_iskeyword(Parser *pParser, SCANNER_KEYWORD nKeyword) {
	if (pParser->nTokenType == SCANNER_TOKEN_KEYWORD) {
		if (((unsigned int)atoi(pParser->cTokenText)) == ((unsigned int)nKeyword)) {
			return RING_TRUE;
		}
	}
	return RING_FALSE;
}

int ring_parser_isliteral(Parser *pParser) { return (pParser->nTokenType == SCANNER_TOKEN_LITERAL); }

int ring_parser_isnumber(Parser *pParser) { return (pParser->nTokenType == SCANNER_TOKEN_NUMBER); }

int ring_parser_isidentifier(Parser *pParser) {
	ring_parser_processkeywords(pParser);
	return (pParser->nTokenType == SCANNER_TOKEN_IDENTIFIER);
}

int ring_parser_isendline(Parser *pParser) { return (pParser->nTokenType == SCANNER_TOKEN_ENDLINE); }

int ring_parser_settoken(Parser *pParser, unsigned int nToken) {
	if ((nToken >= 1) && (nToken <= pParser->nTokensCount)) {
		pParser->nActiveToken = nToken;
		ring_parser_loadtoken(pParser);
		return RING_TRUE;
	}
	return RING_FALSE;
}

int ring_parser_isanykeyword(Parser *pParser) { return (pParser->nTokenType == SCANNER_TOKEN_KEYWORD); }

int ring_parser_isoperator(Parser *pParser, SCANNER_OPERATOR nType) {
	return (pParser->nTokenType == SCANNER_TOKEN_OPERATOR) && (pParser->nTokenIndex == (unsigned int)nType);
}

void ring_parser_keywordtoidentifier(Parser *pParser, unsigned int lIdentifier) {
	List *pList;
	pList = ring_list_getlist(pParser->pTokens, pParser->nActiveToken);
	ring_list_setint(pList, RING_SCANNER_TOKENTYPE, SCANNER_TOKEN_IDENTIFIER);
	if (lIdentifier) {
		ring_list_setstring(pList, RING_SCANNER_TOKENVALUE,
				    RING_KEYWORDS[((unsigned int)atoi(pParser->cTokenText)) - 1]);
		ring_general_lower(ring_list_getstring(pList, RING_SCANNER_TOKENVALUE));
	} else {
		ring_list_setstring(pList, RING_SCANNER_TOKENVALUE,
				    ring_list_getstring(pList, RING_SCANNER_TOKENOPTIONALSTR));
	}
	ring_parser_loadtoken(pParser);
}

void ring_parser_processkeywords(Parser *pParser) {
	/*
	**  Change some keywords to identifiers (Useful for Natural Commands using Classes/Braces)
	**  Check if we have a keyword
	*/
	if (ring_parser_isanykeyword(pParser) &&
	    /* Check keywords that are in the middle of instructions */
	    (ring_parser_iskeyword(pParser, K_TO) || ring_parser_iskeyword(pParser, K_IN) ||
	     ring_parser_iskeyword(pParser, K_FROM) || ring_parser_iskeyword(pParser, K_STEP) ||
	     /* Check keywords releated to if-statement */
	     ((!pParser->nIfCounter) &&
	      (ring_parser_iskeyword(pParser, K_BUT) || ring_parser_iskeyword(pParser, K_OK))) ||
	     /* Check keywords related to Switch-statement */
	     ((!pParser->nSwitchCounter) &&
	      (ring_parser_iskeyword(pParser, K_ON) || ring_parser_iskeyword(pParser, K_CASE) ||
	       ring_parser_iskeyword(pParser, K_OFF))) ||
	     /* Check keywrods related to Try-Catch-Done statement */
	     ((!pParser->nTryCatchCounter) &&
	      (ring_parser_iskeyword(pParser, K_CATCH) || ring_parser_iskeyword(pParser, K_DONE))) ||
	     /* Check the Again keyword */
	     ((!pParser->nDoAgainCounter) && (ring_parser_iskeyword(pParser, K_AGAIN))) ||
	     /* Check keywords shared by if-statement and switch-statement */
	     ((!pParser->nIfCounter) && (!pParser->nSwitchCounter) &&
	      (ring_parser_iskeyword(pParser, K_ELSE) || ring_parser_iskeyword(pParser, K_OTHER)))))
		ring_parser_keywordtoidentifier(pParser, RING_FALSE);
	/* Check keywords related to classes identifiers and general functions */
	else if (ring_parser_isanykeyword(pParser) &&
		 (ring_parser_iskeyword(pParser, K_THIS) || ring_parser_iskeyword(pParser, K_SELF) ||
		  ring_parser_iskeyword(pParser, K_SUPER) || ring_parser_iskeyword(pParser, K_RINGVMSEE) ||
		  ring_parser_iskeyword(pParser, K_RINGVMGIVE) ||
		  ring_parser_iskeyword(pParser, K_RINGVMERRORHANDLER) || ring_parser_iskeyword(pParser, K_MAIN) ||
		  ring_parser_iskeyword(pParser, K_INIT) || ring_parser_iskeyword(pParser, K_OPERATOR) ||
		  ring_parser_iskeyword(pParser, K_BRACESTART) || ring_parser_iskeyword(pParser, K_BRACEEND) ||
		  ring_parser_iskeyword(pParser, K_BRACEEXPREVAL) || ring_parser_iskeyword(pParser, K_BRACEERROR) ||
		  ring_parser_iskeyword(pParser, K_BRACENEWLINE)))
		ring_parser_keywordtoidentifier(pParser, RING_TRUE);
}

int ring_parser_ismultilinecondition(Parser *pParser) {
	int nActiveToken, nMultiLineCondition;
	if (pParser->nParenthesesCounter) {
		return RING_TRUE;
	}
	nMultiLineCondition = RING_FALSE;
	if (ring_parser_isendline(pParser)) {
		nActiveToken = pParser->nActiveToken;
		while (ring_parser_isendline(pParser) && ring_parser_nexttoken(pParser)) {
		}
		nMultiLineCondition =
		    nMultiLineCondition || ring_parser_iskeyword(pParser, K_OR) ||
		    ring_parser_isoperator(pParser, OP_LOGOR) || ring_parser_iskeyword(pParser, K_AND) ||
		    ring_parser_isoperator(pParser, OP_LOGAND) || ring_parser_isoperator(pParser, OP_EQUAL) ||
		    ring_parser_isoperator(pParser, OP_NOTEQUAL) || ring_parser_isoperator(pParser, OP_LESS) ||
		    ring_parser_isoperator(pParser, OP_LESSEQUAL) || ring_parser_isoperator(pParser, OP_GREATER) ||
		    ring_parser_isoperator(pParser, OP_GREATEREQUAL) || ring_parser_isoperator(pParser, OP_BITOR) ||
		    ring_parser_isoperator(pParser, OP_BITAND) || ring_parser_isoperator(pParser, OP_XOR) ||
		    ring_parser_isoperator(pParser, OP_SHL) || ring_parser_isoperator(pParser, OP_SHR);
		pParser->nActiveToken = nActiveToken;
		ring_parser_loadtoken(pParser);
	}
	return nMultiLineCondition;
}
/* Display Errors */

void ring_parser_error(Parser *pParser, const char *cStr) {
	int nRingActiveFile;
	ring_state_cgiheader(pParser->pRingState);
	nRingActiveFile = ring_list_getsize(pParser->pRingState->pRingFilesStack);
	if (pParser->nErrorLine != pParser->nLineNumber) {
		pParser->nErrorLine = pParser->nLineNumber;
		pParser->cLastError = cStr;
		printf("\n%s Line (%d) ", ring_list_getstring(pParser->pRingState->pRingFilesStack, nRingActiveFile),
		       pParser->nLineNumber);
		pParser->nErrorsCount++;
		if (strcmp(cStr, RING_CSTR_EMPTY) != 0) {
			printf("%s", cStr);
		} else {
			printf(RING_PARSER_ERROR_SYNTAXERROR);
		}
		printf("\n");
		return;
	} else if (strcmp(cStr, RING_CSTR_EMPTY) != 0) {
		if ((pParser->cLastError != NULL) && (pParser->cLastError == cStr)) {
			/* Note: We don't need to use strcmp() since error messages are literals */
			return;
		}
		pParser->nErrorsCount++;
	}
	if (strcmp(cStr, RING_CSTR_EMPTY) != 0) {
		pParser->cLastError = cStr;
		printf("\n%s Line (%d) ", ring_list_getstring(pParser->pRingState->pRingFilesStack, nRingActiveFile),
		       pParser->nLineNumber);
		printf("%s\n", cStr);
	}
}
