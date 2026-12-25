#include <string.h>
#include <stdlib.h>
#include "token_parser.h"
#include "user_functions.h"
#include <memory.h>
#include<iostream>

using namespace std;

///////////////////////////////////////////////////////////////////////////////
CTokenParser::CTokenParser()
{
    strExpression = NULL;
    nFuncDepth = 0;
    bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
    
    bThisIsNegativeNumber = false;
    bThisIsPositiveNumber = false;
    bPreviousTokenIsUserFunction = false;
}

///////////////////////////////////////////////////////////////////////////////
CTokenParser::~CTokenParser()
{

}

///////////////////////////////////////////////////////////////////////////////
// Token 분석할 식을 받음
void CTokenParser::PutExpression( char *exp)
{
    nFuncDepth = 0;
    bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
    
    bThisIsNegativeNumber = false;
    bThisIsPositiveNumber = false;
	strExpression = exp;

    bPreviousTokenIsUserFunction = false;
    processingFunctionStack = stack<SFuncDefInfo>();
    parenthesisStack = stack<bool>();
}

///////////////////////////////////////////////////////////////////////////////
bool CTokenParser::GetToken(ItemTokenInfo* pResult)
{
	int            nTknType;
	int            nLength = 0;
        
    pResult->nType = NODE_UNKNOWN;
    pResult->nDetailedType = NODE_UNKNOWN;

    //cout<<"GetToken ["<<strExpression<<"]"<<endl;

	while (1)
	{
        if (
            !bIsAvailableNegativePositiveNumberNowForThePreviousType && 
            ( *strExpression == CHAR_MINUS || *strExpression == CHAR_PLUS) 
           )
        {            
            // Numeric Plus or Minus Operation is impossible ...
            //cout << "GetToken : #1 [" << strExpression << "]" << endl; 
            char* pTempPos = strExpression;
            pTempPos++; //skip minus, plus
            while (*pTempPos == CHAR_SPACE) // 3 * - 2
            {
                pTempPos++;
            }
            nLength = GetNumberCount(pTempPos);
            if (nLength > 0)
            {                
                pResult->nType = NODE_NUMBER;                
                bIsAvailableNegativePositiveNumberNowForThePreviousType = true; 

                if (*strExpression == CHAR_MINUS )
                {
                    //cout << "GetToken : this is the start of a negative value [" << strExpression << "]" << endl;
                    bThisIsNegativeNumber = true;
                }
                else
                {
                    //cout << "GetToken : this is the start of a positive value [" << strExpression << "]" << endl;
                    bThisIsPositiveNumber = true;
                }
                
                strExpression = pTempPos; //skip minus, plus
                
            }
            else
            {
                //'ABC' + 'CDE' , '12'='1'+'2'                
                bThisIsNegativeNumber = false;
                bThisIsPositiveNumber = false;
            }
            //1 - -1 =2, 1 - +1 =0
        }
        else
        {            
            bThisIsNegativeNumber = false;
            bThisIsPositiveNumber = false;
        }

        nTknType = GetTokenType(*strExpression);

        if (nTknType == CHAR_LITERAL)
        {
            nLength = GetIdentifierCount(strExpression);

            char szTemp[sizeof(pResult->strValue)];
            memset(&szTemp, 0x00, sizeof(szTemp));
            if (nLength >= (int)sizeof(szTemp))
            {
                cout << "Too long token" << endl;
                pResult->nType = TKN_ERROR;
                pResult->nLength = 0;
                return false;
            }
            strncpy(szTemp, strExpression, nLength);
            IT_MAP_USER_FUNC itFound;
            if (funcMap.IsThisUserFunction(szTemp, itFound))
            {
                pResult->nType = NODE_USER_FUNCTIION;
                pResult->nDetailedType = USER_FUNCTIION;

                SFuncDefInfo functionToken;
                //memset(&functionToken, 0x00, sizeof(functionToken));
                memcpy(&pResult->userFuncInfo, &itFound->second, sizeof(pResult->userFuncInfo));
                memcpy(&functionToken, &itFound->second, sizeof(functionToken));
                pResult->bThisTokenBelongsToTheUserFunctions = true;

                processingFunctionStack.push(functionToken);
                nFuncDepth++;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
            }
            else
            {
                pResult->nType = NODE_LITERAL;
                pResult->nDetailedType = LITERAL;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = true;
            }
            bIsAvailableNegativePositiveNumberNowForThePreviousType = false; //Literal형에 대해 이후, 음수/양수 부호의 수식계산 불가
        }
        else if (nTknType == CHAR_NUMBER)
        {
            nLength = GetNumberCount(strExpression);
            pResult->nType = NODE_NUMBER;                        
            bIsAvailableNegativePositiveNumberNowForThePreviousType = true; ///=======
        }
        else
        {
            switch (*strExpression)
            {
            case CHAR_SINGLE_QUOTATION:
                nLength = GetLiteralCount(strExpression);
                if (nLength == -1)
                {
                    cout << "NOT End Quotation Mark" << endl;
                    pResult->nType = TKN_ERROR;
                    nLength = 1;
                    pResult->nLength = 0;
                    //break;
                    return false;
                }
                pResult->nType = NODE_LITERAL;
                pResult->nDetailedType = LITERAL;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = true;
                break;

            case CHAR_LEFT_PARENTHESIS:                   // '('
                nLength = 1;
                pResult->nType = NODE_DELIMITER;
                pResult->nDetailedType = LEFT_PARENTHESIS;
                if (nFuncDepth)
                {
                    pResult->bThisTokenBelongsToTheUserFunctions = true;
                }
                parenthesisStack.push(bPreviousTokenIsUserFunction);
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
                break;

            case CHAR_RIGHT_PARENTHESIS:                  // ')'
                nLength = 1;
                pResult->nType = NODE_DELIMITER;
                pResult->nDetailedType = RIGHT_PARENTHESIS;
                if (parenthesisStack.empty()) // 1+2)
                {
                    pResult->nType = TKN_ERROR;
                    break;
                }
                if (parenthesisStack.top()) //function's ) only. not SumInt((1+2)*2, 5)
                {
                    pResult->bThisTokenBelongsToTheUserFunctions = true;
                    memcpy(&pResult->userFuncInfo, &processingFunctionStack.top(), sizeof(pResult->userFuncInfo));

                    processingFunctionStack.pop();
                    nFuncDepth--;
                }
                parenthesisStack.pop();
                bIsAvailableNegativePositiveNumberNowForThePreviousType = true; //function's ) !!!! ///=======
                break;
                            
            case CHAR_COMMA:                
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false;                
                
                //함수내의 , : 만약 함수내에 연산자가 포함된 경우 처리. : SumInt(1+1,2) --> 1 1 + 2 SumInt가 되게끔.
                //------------------------------
                nLength = 1;
                pResult->nType = NODE_DELIMITER;
                pResult->nDetailedType = COMMA;                
                //------------------------------
                break;
                
            case CHAR_PLUS:                               // '+'
                nLength = 1;
                pResult->nType = NODE_CALCULATE_OPERATOR;
                pResult->nDetailedType = OPERATOR_PLUS;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false; // 1 + +1 ==> 2nd + means positive. not plus op
                break;

            case CHAR_MINUS:                              // '-'
                nLength = 1;
                pResult->nType = NODE_CALCULATE_OPERATOR;
                pResult->nDetailedType = OPERATOR_MINUS;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
                break;

            case CHAR_TIMES:                              // '*'
                nLength = 1;
                pResult->nType = NODE_CALCULATE_OPERATOR;
                pResult->nDetailedType = OPERATOR_TIMES;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
                break;

            case CHAR_DEVIDE:                             // '/'
                nLength = 1;
                pResult->nType = NODE_CALCULATE_OPERATOR;
                pResult->nDetailedType = OPERATOR_DEVIDE;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
                break;

            case CHAR_EQUALS:                             // '='
                nLength = 1;
                pResult->nType = NODE_COMPARE_OPERATOR;
                pResult->nDetailedType = COMPARE_EQUALS;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false; // 0 > -1
                break;

            case CHAR_LESS_THAN:                          // '<'
                if (*(strExpression + 1) == CHAR_EQUALS)    // '<='
                {
                    nLength = 2;
                    pResult->nDetailedType = COMPARE_LESS_EQUALS;
                }
                else if (*(strExpression + 1) == CHAR_GREATER_THAN)// '<>'
                {
                    nLength = 2;
                    pResult->nDetailedType = COMPARE_NOT_EQUALS;
                }
                else                                      // '<'
                {
                    nLength = 1;
                    pResult->nDetailedType = COMPARE_LESS_THAN;
                }
                pResult->nType = NODE_COMPARE_OPERATOR;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false; // 0 > -1
                break;

            case CHAR_GREATER_THAN:			              // '>'
                if (*(strExpression + 1) == CHAR_EQUALS)    // '>='
                {
                    nLength = 2;
                    pResult->nDetailedType = COMPARE_GREATER_EQUALS;
                }
                else                                      // '>'
                {
                    nLength = 1;
                    pResult->nDetailedType = COMPARE_GREATER_THAN;
                }
                pResult->nType = NODE_COMPARE_OPERATOR;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false; // 0 > -1
                break;

            case CHAR_NOT:                                  // '!'
                if (*(strExpression + 1) == CHAR_EQUALS)    // '!='
                {
                    nLength = 2;
                    pResult->nType = NODE_COMPARE_OPERATOR;
                    pResult->nDetailedType = COMPARE_NOT_EQUALS;
                }
                else
                {                                         //no only ! 
                    nLength = 1;
                    pResult->nType = TKN_ERROR;
                }
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false; // 0 > -1
                break;

            case CHAR_AND:                                // '&'
                if (*(strExpression + 1) == CHAR_AND)       // '&&'
                    nLength = 2;
                else
                    nLength = 1;
                pResult->nType = NODE_COMPARE_OPERATOR;
                pResult->nDetailedType = COMPARE_AND;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
                break;

            case CHAR_OR:                                 // '|'
                if (*(strExpression + 1) == CHAR_OR)        // '||'
                    nLength = 2;
                else
                    nLength = 1;
                pResult->nType = NODE_COMPARE_OPERATOR;
                pResult->nDetailedType = COMPARE_OR;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
                break;

            case CHAR_SPACE:
                strExpression++;
                continue;

            case CHAR_SEMICOLON:  // ;
            case 0:               // end of expression
                nLength = 0;
                pResult->nLength = nLength;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
                return true;

            case CHAR_COLON: //20130314 placeholder
                // :$ph1 , $ph2, ...
                if (0 == strncmp(PLACE_HOLDER_PREFIX, strExpression, strlen(PLACE_HOLDER_PREFIX))) //20140314
                {
                    //cout << "this is start of a place holder!: " << strExpression << "\n";
                    nLength = GetPlaceHolderLength(strExpression);
                    long nIndex = strtol(strExpression + strlen(PLACE_HOLDER_PREFIX), NULL, 10);
                    if (nLength == -1 || nIndex < 1 || nIndex > MAX_PLACE_HOLDER)
                    {
                        cout << "Invalid Place holder identifier!!" << endl;
                        pResult->nType = TKN_ERROR;
                        nLength = 1;
                        pResult->nLength = 0;                        
                        return false;
                    }                                        
                    pResult->nType = NODE_PLACE_HOLDER; 
                    pResult->nDetailedType = PLACE_HOLDER;
                    bIsAvailableNegativePositiveNumberNowForThePreviousType = true; // :$ph1-1
                }                                
                break;

            default:   // incorrect value
                nLength = 1;
                pResult->nType = TKN_ERROR;
                bIsAvailableNegativePositiveNumberNowForThePreviousType = false;
                cout << "[error] strExpression is " << strExpression << endl;
                break;

            }// end of switch            
        }

        if (nFuncDepth && RIGHT_PARENTHESIS != pResult->nDetailedType)
        {
            pResult->bThisTokenBelongsToTheUserFunctions = true;
            memcpy(&pResult->userFuncInfo, &processingFunctionStack.top(), sizeof(pResult->userFuncInfo));
        }
        
		if (TKN_ERROR == pResult->nType)
		{
            pResult->nLength = 0;
			return false;
		}
                        
        int nSignLength = (bThisIsNegativeNumber || bThisIsPositiveNumber) ? 1 : 0;
        if (nLength + nSignLength >= (int)sizeof(pResult->strValue))
        {
            cout << "Too long token" << endl;
            pResult->nType = TKN_ERROR;
            pResult->nLength = 0;
            return false;
        }

        pResult->nLength = nLength;
        bPreviousTokenIsUserFunction = (NODE_USER_FUNCTIION == pResult->nType);
        
        if (bThisIsNegativeNumber || bThisIsPositiveNumber)
        {
            if (bThisIsNegativeNumber )
            {
                strcat(pResult->strValue, "-");
            }
            else
            {
                strcat(pResult->strValue, "+");
            }            
            strncpy(pResult->strValue+1, strExpression, nLength);
            *(pResult->strValue + nLength+1) = 0;

            if (NULL == strchr(pResult->strValue, '.'))
            {
                pResult->nDetailedType = NUMBER_LONG;
            }
            else
            {
                pResult->nDetailedType = NUMBER_FLOAT;
            }
        }
        else
        {
            strncpy(pResult->strValue, strExpression, nLength);
            *(pResult->strValue + nLength) = 0;

            if (pResult->nType == NODE_NUMBER)
            {
                if (NULL == strchr(pResult->strValue, '.'))
                {
                    pResult->nDetailedType = NUMBER_LONG;
                }
                else
                {
                    pResult->nDetailedType = NUMBER_FLOAT;
                }                
            }               
        }
               
        if (pResult->nType == NODE_NUMBER)
        {
            char* pDot = strchr(pResult->strValue, '.');
            if (NULL == strpbrk(pResult->strValue, "0123456789") ||
                (pDot != NULL && strchr(pDot + 1, '.') != NULL)) // . , 1.2.3
            {
                cout << "Invalid number" << endl;
                pResult->nType = TKN_ERROR;
                pResult->nLength = 0;
                return false;
            }
        }

        strExpression += nLength;
		
		nLength = 0;
		return true;

	}// end of while

	return false;
}

///////////////////////////////////////////////////////////////////////////////
int CTokenParser::GetPlaceHolderLength(char *strexp)
{
    // :$ph1 , $ph2, ...
    int nCount = strlen(PLACE_HOLDER_PREFIX) ;
    char *imsiPtr = strexp  ;
    imsiPtr += nCount;
    int MAX_LOOP = 30;
    for (int i = 0; i<MAX_LOOP; i++)
    {
        if (*imsiPtr == 0x00)
        {
            if (nCount == strlen(PLACE_HOLDER_PREFIX))
            {
                //error!! :$ph only!
                return -1;
            }
            else
            {
                return nCount;
            }
        }
        else if ( *imsiPtr >= 0x30 && *imsiPtr <= 0x39 )
        {
            imsiPtr++;
            nCount++;
        }
        else
        {            
            if (nCount == strlen(PLACE_HOLDER_PREFIX))
            {
                //error!! :$ph only!
                return -1;
            }
            return nCount;
        }        
    }

    return -1;
}

///////////////////////////////////////////////////////////////////////////////
int CTokenParser::GetTokenType(char chexp)
{   
	if (((chexp >= 'A') && (chexp <= 'z')) || chexp == '_' )
	{
		return CHAR_LITERAL;
	}
    else if ( (chexp >= 0x30 && chexp <= 0x39) || chexp == '.' )
	{
		return CHAR_NUMBER;
	}
    else if (chexp == 0x20 )
    {
        return CHAR_SPACE;
    }
	else
	{
		return false;
	}
}

///////////////////////////////////////////////////////////////////////////////
int CTokenParser::GetIdentifierCount( char *strexp)
{
	int  nRet;
	int  nCount = 0;
	char *imsiPtr;

	imsiPtr = strexp;

	while (1)
	{
		nRet = GetTokenType(*imsiPtr);
		if (nRet == CHAR_LITERAL || nRet == CHAR_NUMBER)
		{
			imsiPtr++;
			nCount++;
		}
		else
		{
			return nCount;
		}
	}// end of while
}

///////////////////////////////////////////////////////////////////////////////
int CTokenParser::GetNumberCount( char *strexp)
{
	int nCount = 0;
	char *imsiPtr;
	imsiPtr = strexp;

	while (1)
	{
		if (GetTokenType(*imsiPtr) == CHAR_NUMBER)
		{
			imsiPtr++;
			nCount++;
		}
        else
        {
            return nCount;
        }			
	}
}

///////////////////////////////////////////////////////////////////////////////
int CTokenParser::GetLiteralCount( char *strexp)
{
	int nCount = 0;
	char *imsiPtr;

	imsiPtr = strexp;
	if (*imsiPtr == CHAR_SINGLE_QUOTATION)          // 시작 quotation
	{
		imsiPtr++;
		nCount++;
	}

	while (1)
	{
		if (*imsiPtr == 0x00)
			return -1;
		else if (*imsiPtr == CHAR_SINGLE_QUOTATION) // 끝 quotation
		{
			nCount++;
			return nCount;
		}
		else
		{
			imsiPtr++;
			nCount++;
		}
	}// end of while	
}

///////////////////////////////////////////////////////////////////////////////
int CTokenParser::GetTokenType(char * chexp)
{
	for (int i = 0; i < (int)strlen(chexp); i++)
	{
        if (GetTokenType(chexp[i]) == CHAR_LITERAL)
        {
            return NODE_LITERAL;
        }			
	}
	return NODE_NUMBER;
}

