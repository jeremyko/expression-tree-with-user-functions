
#include "expression_tree.h"
#include <memory.h>
#include <string.h>
#include <limits.h>

///////////////////////////////////////////////////////////////////////////////
// Priority of Operator
const int MAX_OP_PRIORITY_TABLE_CNT = 12;

typedef struct _struct_OpPriority
{
    int nOpType;
    int nPriority;
} type_struct_OpPriority;

type_struct_OpPriority OpPriorityTable[MAX_OP_PRIORITY_TABLE_CNT] =
{
    { COMPARE_OR,               1 },    // '|'
    { COMPARE_AND,              2 },    // '&'
    { COMPARE_EQUALS,           3 },    // '='
    { COMPARE_NOT_EQUALS,       3 },    // '<>' '!='
    { COMPARE_GREATER_THAN,     3 },    // '>'
    { COMPARE_GREATER_EQUALS,   3 },    // '>='
    { COMPARE_LESS_THAN,        3 },    // '<'
    { COMPARE_LESS_EQUALS,      3 },    // '<='    

    { OPERATOR_PLUS,            4 },    // +
    { OPERATOR_MINUS,           4 },    // -   
    { OPERATOR_TIMES,           5 },    // *
    { OPERATOR_DEVIDE,          5 }     // /     
};

///////////////////////////////////////////////////////////////////////////////
ExpressionTree::ExpressionTree() 
{
    memStatus = 0;
    root_node = NULL;        
    nDepthOfTree = 0;           
}

///////////////////////////////////////////////////////////////////////////////
ExpressionTree::~ExpressionTree()
{   
    DeleteExpressionTree(root_node);    
    cout << "memStatus: " << memStatus << "\n";
}


///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::IsUserFunction(ItemTokenInfo* pNodeInfo)
{    
    if (pNodeInfo->nType == NODE_USER_FUNCTIION)    
    {        
        return true;
    }
        
    return false;
}

///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::IsOperator(ItemTokenInfo* pNodeInfo)
{
    if (pNodeInfo->nType == NODE_COMPARE_OPERATOR || pNodeInfo->nType == NODE_CALCULATE_OPERATOR)
    {        
        return true;
    }    

    return false;
}

///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::IsOperand(ItemTokenInfo* pNodeInfo)
{
    if (!IsOperator(pNodeInfo) &&
        pNodeInfo->nDetailedType != LEFT_PARENTHESIS &&
        pNodeInfo->nDetailedType != RIGHT_PARENTHESIS &&
        pNodeInfo->nDetailedType != COMMA
        )
    {        
        return true;
    }
    
    return false;
}

///////////////////////////////////////////////////////////////////////////////
int ExpressionTree::GetOperatortPriority(ItemTokenInfo* pNodeInfo)
{
    for (int i = 0; i < MAX_OP_PRIORITY_TABLE_CNT; i++)
    {
        if (pNodeInfo->nDetailedType == OpPriorityTable[i].nOpType)
        {
            return OpPriorityTable[i].nPriority;
        }
    }
    return 0;
}

///////////////////////////////////////////////////////////////////////////////
int ExpressionTree::GetOperatorPrecedence(ItemTokenInfo* pNodeInfo1, ItemTokenInfo* pNodeInfo2)
{    
    int nPriority1 = 0;
    int nPriority2 = 0;

    nPriority1 = GetOperatortPriority(pNodeInfo1);
    nPriority2 = GetOperatortPriority(pNodeInfo2);

    if (nPriority1 > nPriority2)
    {
        return -1;
    }
    else if (nPriority1 < nPriority2)
    {
        return 1;
    }

    return 0;
}


///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::SetInfixExpression(const char* inFix)
{       
    cout << "Infix:" << inFix << "\n";        
    vector<ItemTokenInfo>().swap(vecPostfixResult);
    DeleteExpressionTree(root_node);
    //vecPostfixResult.shrink_to_fit();
                        
    CTokenParser parser(userFuncs);
    parser.PutExpression((char*)inFix);

    stack<ItemTokenInfo> opStack;
    string postFixString = "";    
    bool bErrorOccurred = false;
    bool bOperandExpected = true;     //false if an operator, ',' or ')' should come
    int  nPrevDetailedType = -1;
    stack<int> funcArgCntStack;       //number of arguments of the functions being parsed

    while (1)
    {
        ItemTokenInfo token;
        if (!parser.GetToken(&token))
        {
            bErrorOccurred = true;
            break;
        }

        if (0 == token.nLength)
        {
            break;
        }

        #ifdef _DEBUG_MORE_
        cout << __LINE__ << ": token.nLength=" << token.nLength  << " token.nType=" << token.nType
             << " token.strTokenValue= " << token.strValue  <<  "\n";
        #endif
        
        if (USER_FUNCTIION == nPrevDetailedType && LEFT_PARENTHESIS != token.nDetailedType)
        {
            bErrorOccurred = true; // SumInt 1
            break;
        }

        if (IsUserFunction(&token) || IsOperand(&token) || LEFT_PARENTHESIS == token.nDetailedType)
        {
            if (!bOperandExpected)
            {
                bErrorOccurred = true; // 1 2
                break;
            }
            if (LEFT_PARENTHESIS == token.nDetailedType && USER_FUNCTIION == nPrevDetailedType)
            {
                funcArgCntStack.push(1);
            }
            bOperandExpected = !IsOperand(&token) || IsUserFunction(&token);
        }
        else if (RIGHT_PARENTHESIS == token.nDetailedType)
        {
            if (bOperandExpected)
            {
                if (LEFT_PARENTHESIS != nPrevDetailedType || !token.bThisTokenBelongsToTheUserFunctions)
                {
                    bErrorOccurred = true; // (1+)
                    break;
                }
                funcArgCntStack.top() = 0; // GetInt100()
            }
            if (token.bThisTokenBelongsToTheUserFunctions)
            {
                if (funcArgCntStack.top() != token.userFuncInfo.ntotalInputArgCnt)
                {
                    bErrorOccurred = true; // SumInt(1,2,3)
                    break;
                }
                funcArgCntStack.pop();
            }
            bOperandExpected = false;
        }
        else // operator, comma
        {
            if (bOperandExpected || (COMMA == token.nDetailedType && !token.bThisTokenBelongsToTheUserFunctions))
            {
                bErrorOccurred = true; // 1 + * 2 , 1,2
                break;
            }
            bOperandExpected = true;
        }
        nPrevDetailedType = token.nDetailedType;

        if (IsUserFunction(&token))
        {
            opStack.push(token); //no precedence between functions 
        }
        else if (IsOperand(&token))
        {
            postFixString += " ";
            postFixString += token.strValue;
            vecPostfixResult.push_back(token);            
        }
        else if (IsOperator(&token))
        {
            while ( !opStack.empty() &&
                     LEFT_PARENTHESIS != opStack.top().nDetailedType && 
                     GetOperatorPrecedence(&opStack.top(), &token) <= 0 
                  )
            {                
                postFixString += " ";
                postFixString += opStack.top().strValue;
                vecPostfixResult.push_back(opStack.top());
                opStack.pop();                
            }
            opStack.push(token);            
        }
        else if (COMMA == token.nDetailedType && token.bThisTokenBelongsToTheUserFunctions ) // SumInt(1+1, 2)
        {
            while (!opStack.empty() &&
                    LEFT_PARENTHESIS != opStack.top().nDetailedType                     
                  )
            {
                postFixString += " ";
                postFixString += opStack.top().strValue;
                vecPostfixResult.push_back(opStack.top());
                opStack.pop();
            }           

            ItemTokenInfo leftParenthesis = opStack.top();
            opStack.pop();
            bool bFunctionArgs = !opStack.empty() && IsUserFunction(&opStack.top());
            if (!bFunctionArgs)
            {
                bErrorOccurred = true; // SumInt((1,2))
                break;
            }
            opStack.push(leftParenthesis);
            funcArgCntStack.top()++;
        }
        else if (LEFT_PARENTHESIS == token.nDetailedType)
        {            
            opStack.push(token);
        }
        else if (RIGHT_PARENTHESIS == token.nDetailedType) 
        {
            //pop till starting '('
            while (!opStack.empty())
            {                
                if (LEFT_PARENTHESIS == opStack.top().nDetailedType)
                {
                    if (token.bThisTokenBelongsToTheUserFunctions)
                    {
                        //pop till starting function name 
                        opStack.pop(); 
                        
                        postFixString += " ";
                        postFixString += opStack.top().strValue; //function name
                        vecPostfixResult.push_back(opStack.top());
                        opStack.pop();
                        
                        break; 
                    }
                    else
                    {
                        opStack.pop();                         
                        break; 
                    }                    
                }
                postFixString += " ";
                postFixString += opStack.top().strValue;
                vecPostfixResult.push_back(opStack.top());
                                
                opStack.pop();
            }
        } //RIGHT_PARENTHESIS
    }

    if (bErrorOccurred || bOperandExpected)
    {
        cout << "ERROR : Wrong Expression!!\n";
        return false;
    }

    while (!opStack.empty())
    {
        if (LEFT_PARENTHESIS == opStack.top().nDetailedType) // (1+2
        {
            cout << "ERROR : Wrong Expression!!\n";
            return false;
        }
        postFixString += " ";
        postFixString += opStack.top().strValue;

        vecPostfixResult.push_back(opStack.top());

        opStack.pop();        
    }

    cout << "Postfix is: " << postFixString << endl;
    
    return BuildExpressionTree();    
}


///////////////////////////////////////////////////////////////////////////////
expression_node* ExpressionTree::CreateTreeNode()
{
    expression_node* node = new expression_node;   

    treeNodeMemRepository.push(node);
    ++memStatus;
    return node;
}

///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::CheckCompareError(expression_node* pOpRsltLeft, expression_node* pOpRsltRight)
{       
    if ( pOpRsltLeft->expressionResult.nResultType == pOpRsltRight->expressionResult.nResultType )
    {
        return true;
    }
    else if ( pOpRsltLeft->expressionResult.nResultType != pOpRsltRight->expressionResult.nResultType )
    {
        return false;
    }
    else
    {
        if ( pOpRsltLeft->expressionResult.nResultDetailedType != pOpRsltRight->expressionResult.nResultDetailedType )
        {
            return false;
        }

        return true;
    }
}

///////////////////////////////////////////////////////////////////////////////
void ExpressionTree::SetEvaluationFail(expression_node *root, const char* strReason)
{
    cout << "Error : " << strReason << "\n";
    root->expressionResult.bResult = false;
    root->expressionResult.nResultType = NODE_UNKNOWN;
    root->expressionResult.nResultDetailedType = NODE_UNKNOWN;
}

///////////////////////////////////////////////////////////////////////////////
void ExpressionTree::EvaluateStringCondition(   
    expression_node *root, 
    expression_node* pRsltLeft,
    expression_node* pRsltRight    )
{
    //cout << "(" <<__func__<<":"<<__LINE__ << ") debug" << "\n"; //debug
    root->expressionResult.bResult = false;

    switch (root->nDetailedType)
    {
    case OPERATOR_PLUS:
        root->expressionResult.strResult = pRsltLeft->expressionResult.strResult + pRsltRight->expressionResult.strResult;
        break;
	case COMPARE_EQUALS:
		if ( pRsltLeft->expressionResult.strResult == pRsltRight->expressionResult.strResult )  //20140408
		{
			root->expressionResult.bResult = true;
		}
	    /*
	    //-------------------------------------------------------------
        // 20140408 : % 
        if ( pRsltLeft->expressionResult.strResult [ 0 ] != CHAR_PERCENT &&
             pRsltLeft->expressionResult.strResult [ strlen ( pRsltLeft->expressionResult.strResult ) - 1 ] != CHAR_PERCENT  &&
             pRsltRight->expressionResult.strResult [ 0 ] != CHAR_PERCENT &&
             pRsltRight->expressionResult.strResult [ strlen ( pRsltRight->expressionResult.strResult ) - 1 ] != CHAR_PERCENT
             )
        {
            if ( strcmp ( pRsltLeft->expressionResult.strResult, pRsltRight->expressionResult.strResult ) == 0 )  //20140408
            {
                root->expressionResult.bResult = true;
            }
        }
        else            
        {
            if ( pRsltLeft->expressionResult.strResult [ 0 ] == CHAR_PERCENT && 
                 pRsltLeft->expressionResult.strResult [ strlen ( pRsltLeft->expressionResult.strResult ) -1 ] != CHAR_PERCENT )
            {
                // '%99'='AA99'
                char* pTemp = strstr ( pRsltRight->expressionResult.strResult, &pRsltLeft->expressionResult.strResult [ 1 ] );
                if ( pTemp != 0x00 && ! strcmp ( &pRsltLeft->expressionResult.strResult [ 1 ], pTemp ) )
                {
                    root->expressionResult.bResult = true;
                }
            }
            else if ( pRsltLeft->expressionResult.strResult [ 0 ] == CHAR_PERCENT &&
                      pRsltLeft->expressionResult.strResult [ strlen ( pRsltLeft->expressionResult.strResult ) - 1 ] == CHAR_PERCENT )
            {
                // '%678%'='12345678A'
                char szTemp [ 1024 ];
                memset ( &szTemp, 0x00, sizeof( szTemp ) );
                strncpy ( szTemp, &pRsltLeft->expressionResult.strResult[1], strlen ( pRsltLeft->expressionResult.strResult ) - 2 );
                char* pTemp = strstr ( pRsltRight->expressionResult.strResult, szTemp );

                if ( pTemp != 0x00  )
                {
                    root->expressionResult.bResult = true;
                }                
            }
            else if ( pRsltRight->expressionResult.strResult [ 0 ] == CHAR_PERCENT &&
                      pRsltRight->expressionResult.strResult [ strlen ( pRsltRight->expressionResult.strResult ) - 1 ] != CHAR_PERCENT )
            {
                // 'AA99' = '%99'                
                char* pTemp = strstr ( pRsltLeft->expressionResult.strResult, &pRsltRight->expressionResult.strResult [ 1 ] );
                if ( pTemp != 0x00 && !strcmp ( &pRsltRight->expressionResult.strResult [ 1 ], pTemp ) )
                {
                    root->expressionResult.bResult = true;
                }
            }
            else if ( pRsltRight->expressionResult.strResult [ 0 ] == CHAR_PERCENT &&
                      pRsltRight->expressionResult.strResult [ strlen ( pRsltRight->expressionResult.strResult ) - 1 ] == CHAR_PERCENT )
            {
                // '12345678A' = '%678%'
                char szTemp [ 1024 ];
                memset ( &szTemp, 0x00, sizeof( szTemp ) );
                strncpy ( szTemp, &pRsltRight->expressionResult.strResult [ 1 ], strlen ( pRsltRight->expressionResult.strResult ) - 2 );
                char* pTemp = strstr ( pRsltLeft->expressionResult.strResult, szTemp );

                if ( pTemp != 0x00 )
                {
                    root->expressionResult.bResult = true;
                }
            }
        }        
        //-------------------------------------------------------------
		*/
        break;

    case COMPARE_NOT_EQUALS:
        if ( pRsltLeft->expressionResult.strResult != pRsltRight->expressionResult.strResult )
        {
            root->expressionResult.bResult = true;
        }        
        break;

    case COMPARE_GREATER_THAN:
        if ( pRsltLeft->expressionResult.strResult > pRsltRight->expressionResult.strResult )
        {
            root->expressionResult.bResult = true;
        }        
        break;

    case COMPARE_GREATER_EQUALS:
        if ( pRsltLeft->expressionResult.strResult >= pRsltRight->expressionResult.strResult )
        {
            root->expressionResult.bResult = true;
        }
        break;

    case COMPARE_LESS_THAN:
        if ( pRsltLeft->expressionResult.strResult < pRsltRight->expressionResult.strResult )
        {
            root->expressionResult.bResult = true;
        }
        break;

    case COMPARE_LESS_EQUALS:
        if ( pRsltLeft->expressionResult.strResult <= pRsltRight->expressionResult.strResult )
        {
            root->expressionResult.bResult = true;
        }
        break;

    default: // 'a'-'b'
        SetEvaluationFail(root, "unsupported operation");
        return;
    }

    if (root->nType == NODE_CALCULATE_OPERATOR)
    {        
        root->expressionResult.bResult = true;
        root->expressionResult.nResultType = NODE_LITERAL;
        root->expressionResult.nResultDetailedType = LITERAL;
    }     
    else if ( root->nType == NODE_COMPARE_OPERATOR )
    {
        root->expressionResult.nResultType = NODE_BOOL;
        root->expressionResult.nResultDetailedType = BOOL_TYPE;
    }
}

///////////////////////////////////////////////////////////////////////////////
void ExpressionTree::EvaluateBoolCondition (
    expression_node *root,
    expression_node* pRsltLeft,
    expression_node* pRsltRight )
{
    root->expressionResult.bResult = false;

    switch ( root->nDetailedType )
    {
    case COMPARE_AND:
        if ( pRsltLeft->expressionResult.bResult && pRsltRight->expressionResult.bResult )
        {
            root->expressionResult.bResult = true;
        }
        break;
    case COMPARE_OR:
        if ( pRsltLeft->expressionResult.bResult || pRsltRight->expressionResult.bResult )
        {
            root->expressionResult.bResult = true;
        }
        break;
    case COMPARE_EQUALS:
        if ( pRsltLeft->expressionResult.bResult == pRsltRight->expressionResult.bResult )
        {
            root->expressionResult.bResult = true;
        }
        break;
    case COMPARE_NOT_EQUALS:
        if ( pRsltLeft->expressionResult.bResult != pRsltRight->expressionResult.bResult )
        {
            root->expressionResult.bResult = true;
        }
        break;
    default: // (1=1)+(1=1)
        SetEvaluationFail ( root, "unsupported operation" );
        return;
    }

    root->expressionResult.nResultType = NODE_BOOL;
    root->expressionResult.nResultDetailedType = BOOL_TYPE;
}


///////////////////////////////////////////////////////////////////////////////
void ExpressionTree::EvaluateNumericCondition(  
    expression_node *root,
    expression_node* pRsltLeft,
    expression_node* pRsltRight  )
{       
            
    //cout << "(" <<__func__<<":"<<__LINE__ << ") debug" << "\n"; //debug
    int  nCase = 0;
    long  nLongLeft = 0;
    long  nLongRight = 0;
    float nFloatLeft = 0;
    float nFloatRight = 0;

    nCase = nCase & 0xffff;
   
    if ( pRsltLeft->expressionResult.nResultDetailedType == NUMBER_LONG )
    {
        nLongLeft = pRsltLeft->expressionResult.nResultLong;
        nCase = nCase | CASE_L_LONG;
    }
    else if ( pRsltLeft->expressionResult.nResultDetailedType == NUMBER_FLOAT )
    {
        nFloatLeft = pRsltLeft->expressionResult.nResultFloat;
        nCase = nCase | CASE_L_FLOAT;
    }

    if ( pRsltRight->expressionResult.nResultDetailedType == NUMBER_LONG )
    {
        nLongRight = pRsltRight->expressionResult.nResultLong;
        nCase = nCase | CASE_R_LONG;
    }
    else if ( pRsltRight->expressionResult.nResultDetailedType == NUMBER_FLOAT )
    {
        nFloatRight = pRsltRight->expressionResult.nResultFloat;
        nCase = nCase | CASE_R_FLOAT;
    }

    //cout << "nCase : " << nCase <<  "\n";
    //cout << "nLongLeft : " << nLongLeft << "/ nLongRight:" << nLongRight << "\n";
    //cout << "nFloatLeft: " << nFloatLeft << "/ nFloatRight:" << nFloatRight << "\n";
        
    if ( nCase == CASE_L_LONG_R_LONG )
    {
        root->expressionResult.nResultType = NODE_NUMBER;
        root->expressionResult.nResultDetailedType = NUMBER_LONG;
    }
    else if ( nCase == CASE_L_LONG_R_FLOAT || nCase == CASE_L_FLOAT_R_LONG || nCase == CASE_L_FLOAT_R_FLOAT )
    {
        root->expressionResult.nResultType = NODE_NUMBER;
        root->expressionResult.nResultDetailedType = NUMBER_FLOAT;
    }
    
    root->expressionResult.bResult = false;

    switch ( root->nDetailedType )
    {
    case OPERATOR_PLUS:
        if ( nCase == CASE_L_LONG_R_LONG )
        {
            root->expressionResult.nResultLong = nLongLeft + nLongRight;
        }
        else if ( nCase == CASE_L_LONG_R_FLOAT )
        {
            root->expressionResult.nResultFloat = nLongLeft + nFloatRight;
        }
        else if ( nCase == CASE_L_FLOAT_R_LONG )
        {
            root->expressionResult.nResultFloat = nFloatLeft + nLongRight;
        }
        else if ( nCase == CASE_L_FLOAT_R_FLOAT )
        {
            root->expressionResult.nResultFloat = nFloatLeft + nFloatRight;
        }
        break;
    case OPERATOR_MINUS:
        if ( nCase == CASE_L_LONG_R_LONG )
        {
            root->expressionResult.nResultLong = nLongLeft - nLongRight;
        }
        else if ( nCase == CASE_L_LONG_R_FLOAT )
        {
            root->expressionResult.nResultFloat = nLongLeft - nFloatRight;
        }
        else if ( nCase == CASE_L_FLOAT_R_LONG )
        {
            root->expressionResult.nResultFloat = nFloatLeft - nLongRight;
        }
        else if ( nCase == CASE_L_FLOAT_R_FLOAT )
        {
            root->expressionResult.nResultFloat = nFloatLeft - nFloatRight;
        }
        break;
    case OPERATOR_TIMES:
        if ( nCase == CASE_L_LONG_R_LONG )
        {
            root->expressionResult.nResultLong = nLongLeft * nLongRight;
        }
        else if ( nCase == CASE_L_LONG_R_FLOAT )
        {
            root->expressionResult.nResultFloat = nLongLeft * nFloatRight;
        }
        else if ( nCase == CASE_L_FLOAT_R_LONG )
        {
            root->expressionResult.nResultFloat = nFloatLeft * nLongRight;
        }
        else if ( nCase == CASE_L_FLOAT_R_FLOAT )
        {
            root->expressionResult.nResultFloat = nFloatLeft * nFloatRight;
        }
        break;
    case OPERATOR_DEVIDE:
        if ( ( ( nCase & CASE_R_LONG ) && nLongRight == 0 ) || ( ( nCase & CASE_R_FLOAT ) && nFloatRight == 0 ) )
        {
            SetEvaluationFail ( root, "division by zero" );
            return;
        }
        if ( nCase == CASE_L_LONG_R_LONG )
        {
            if ( nLongRight == -1 && nLongLeft == LONG_MIN )
            {
                SetEvaluationFail ( root, "invalid division" );
                return;
            }
            root->expressionResult.nResultLong = nLongLeft / nLongRight;
        }
        else if ( nCase == CASE_L_LONG_R_FLOAT )
        {
            root->expressionResult.nResultFloat = nLongLeft / nFloatRight;
        }
        else if ( nCase == CASE_L_FLOAT_R_LONG )
        {
            root->expressionResult.nResultFloat = nFloatLeft / nLongRight;
        }
        else if ( nCase == CASE_L_FLOAT_R_FLOAT )
        {
            root->expressionResult.nResultFloat = nFloatLeft / nFloatRight;
        }
        break;
    case COMPARE_EQUALS:
        if ( nCase == CASE_L_LONG_R_LONG )
        {
            if ( nLongLeft == nLongRight )
            {
                root->expressionResult.bResult = true;
            }            
        }
        else if ( nCase == CASE_L_LONG_R_FLOAT )
        {
            if ( nLongLeft == nFloatRight )
            {
                root->expressionResult.bResult = true;
            }            
        }
        else if ( nCase == CASE_L_FLOAT_R_LONG )
        {
            if ( nFloatLeft == nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_FLOAT )
        {
            if ( nFloatLeft == nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        break;
    case COMPARE_NOT_EQUALS:
        if ( nCase == CASE_L_LONG_R_LONG )
        {
            if ( nLongLeft != nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_LONG_R_FLOAT )
        {
            if ( nLongLeft != nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_LONG )
        {
            if ( nFloatLeft != nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_FLOAT )
        {
            if ( nFloatLeft != nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        break;
    case COMPARE_GREATER_THAN:
        if ( nCase == CASE_L_LONG_R_LONG )
        {
            if ( nLongLeft > nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_LONG_R_FLOAT )
        {
            if ( nLongLeft > nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_LONG )
        {
            if ( nFloatLeft > nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_FLOAT )
        {
            if ( nFloatLeft > nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        break;
    case COMPARE_GREATER_EQUALS:
        if ( nCase == CASE_L_LONG_R_LONG )
        {
            if ( nLongLeft >= nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_LONG_R_FLOAT )
        {
            if ( nLongLeft >= nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_LONG )
        {
            if ( nFloatLeft >= nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_FLOAT )
        {
            if ( nFloatLeft >= nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        break;
    case COMPARE_LESS_THAN:
        if ( nCase == CASE_L_LONG_R_LONG )
        {
            if ( nLongLeft < nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_LONG_R_FLOAT )
        {
            if ( nLongLeft < nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_LONG )
        {
            if ( nFloatLeft < nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_FLOAT )
        {
            if ( nFloatLeft < nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        break;
    case COMPARE_LESS_EQUALS:
        if ( nCase == CASE_L_LONG_R_LONG )
        {
            if ( nLongLeft <= nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_LONG_R_FLOAT )
        {
            if ( nLongLeft <= nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_LONG )
        {
            if ( nFloatLeft <= nLongRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        else if ( nCase == CASE_L_FLOAT_R_FLOAT )
        {
            if ( nFloatLeft <= nFloatRight )
            {
                root->expressionResult.bResult = true;
            }
        }
        break;       
    default: // 1 & 1
        SetEvaluationFail ( root, "unsupported operation" );
        return;
    }
    
    if ( root->nType == NODE_COMPARE_OPERATOR )
    {
        root->expressionResult.nResultType = NODE_BOOL;
        root->expressionResult.nResultDetailedType = BOOL_TYPE;
    }
    else if ( root->nType == NODE_CALCULATE_OPERATOR )
    {
        root->expressionResult.bResult = true;
    }   

}


///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::SetRealPlaceHolderValue( expression_node* root)
{    
    if (root == NULL)
    {
        return true;
    }

    if (root->nType != NODE_PLACE_HOLDER)
    {
        return true;
    }

    int nIndex = atoi(root->strVal.c_str() + strlen(PLACE_HOLDER_PREFIX)) - 1;
    if (nIndex < 0)
    {
        root->expressionResult.bResult = false;        
        return false;
    }

    //$ph1 / :$ph2            
    if ( placeHolderArray [ nIndex ].GetDataType ( ) == NODE_LITERAL )
    {   
        root->expressionResult.strResult = placeHolderArray [ nIndex ].GetStringData ( );
    }
    else if ( placeHolderArray [ nIndex ].GetDataType ( ) == NODE_NUMBER )
    {
        if ( placeHolderArray [ nIndex ].GetDetailedDataType ( ) == NUMBER_LONG )
        {
            root->expressionResult.nResultLong = placeHolderArray [ nIndex ].GetNumberLongData ( );
        }
        else if ( placeHolderArray [ nIndex ].GetDetailedDataType ( ) == NUMBER_FLOAT )
        {
            root->expressionResult.nResultFloat = placeHolderArray [ nIndex ].GetNumberFloatData ( );
        }
    }

    root->expressionResult.nResultType = placeHolderArray [ nIndex ].GetDataType ( );
    root->expressionResult.nResultDetailedType = placeHolderArray [ nIndex ].GetDetailedDataType ( );
    
    return true;  
}

///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::PrepareFunctionArgs(expression_node *root)
{
    expression_node* pArg = root->left;

    for (int i = 0; i < root->userFuncInfo.ntotalInputArgCnt; i++)
    {
        SetRealPlaceHolderValue(pArg);

        int nArgType = root->userFuncInfo.nFuncArgsTypes[i];
        int nResultType = pArg->expressionResult.nResultType;

        if (FUNC_ARG_STR == nArgType)
        {
            if (nResultType != NODE_LITERAL)
            {
                return false;
            }
        }
        else if (FUNC_ARG_BOOL == nArgType)
        {
            if (nResultType != NODE_BOOL)
            {
                return false;
            }
        }
        else
        {
            if (nResultType != NODE_NUMBER)
            {
                return false;
            }
            if (FUNC_ARG_FLOAT == nArgType)
            {
                if (NUMBER_LONG == pArg->expressionResult.nResultDetailedType)
                {
                    pArg->expressionResult.nResultFloat = (float)pArg->expressionResult.nResultLong;
                }
            }
            else if (NUMBER_FLOAT == pArg->expressionResult.nResultDetailedType)
            {
                //function takes integer : SumInt(1.5, 2) --> SumInt(1, 2)
                pArg->expressionResult.nResultLong = (long)pArg->expressionResult.nResultFloat;
            }
        }

        pArg = (i == 0) ? root->right : pArg->rightSiblingForMore2funcArgs;
    }

    return true;
}

///////////////////////////////////////////////////////////////////////////////
void ExpressionTree::RemoveQuotationsOfPlaceHolder(expression_node *root)
{
    //value of placeholder can be both abc and 'abc'
    string& strResult = root->expressionResult.strResult;
    size_t nLength = strResult.length();

    if (root->nType == NODE_PLACE_HOLDER && nLength >= 2 &&
        strResult[0] == CHAR_SINGLE_QUOTATION && strResult[nLength - 1] == CHAR_SINGLE_QUOTATION)
    {
        strResult = strResult.substr(1, nLength - 2);
    }
}

///////////////////////////////////////////////////////////////////////////////
void ExpressionTree::EvaluateLogic(expression_node *root, expression_node* pRsltLeft, expression_node* pRsltRight)
{
    //clear the result of previous evaluation
    root->expressionResult.bResult = false;
    root->expressionResult.nResultType = NODE_UNKNOWN;
    root->expressionResult.nResultDetailedType = NODE_UNKNOWN;
    root->expressionResult.strResult.clear();

    if (root->nType == NODE_USER_FUNCTIION) //////////////////////////
    {  
        if (PrepareFunctionArgs(root) && userFuncs.InvokeUserFunction(root,  pRsltLeft,  pRsltRight ))
        {   
            //TODO remove converting !!!
            if (root->userFuncInfo.nReturnType == FUNC_RTN_STR)
            {
                root->expressionResult.nResultType = NODE_LITERAL;
                root->expressionResult.nResultDetailedType = LITERAL;
                
                root->expressionResult.bResult = true; 
            }
            else if (root->userFuncInfo.nReturnType == FUNC_RTN_NUM)
            {
                root->expressionResult.nResultType = NODE_NUMBER;
                root->expressionResult.nResultDetailedType = root->userFuncInfo.nDetailedReturnType;
                
                root->expressionResult.bResult = true; 
            }
            else if (root->userFuncInfo.nReturnType == FUNC_RTN_BOOL)
            {
                root->expressionResult.nResultType = NODE_BOOL;
                root->expressionResult.nResultDetailedType = BOOL_TYPE;                
            }
        }
        else
        {
            SetEvaluationFail(root, "user function");
        }
        
    } // if (root->nType == NODE_USER_FUNCTIION)
    else
    {
        SetRealPlaceHolderValue ( pRsltLeft );  //20140314 
        SetRealPlaceHolderValue ( pRsltRight );

        if (!CheckCompareError(pRsltLeft, pRsltRight))
        {
            cout << "Error : CheckCompareError" << "\n";            
            root->expressionResult.bResult = false;
            return;
        }

        if ( pRsltLeft->expressionResult.nResultType == NODE_LITERAL && pRsltRight->expressionResult.nResultType == NODE_LITERAL )
        {
            //if expression is '12'='1'+'2' , strip off both side's single quotations..
            if ( pRsltLeft->strVal [ 0 ] == CHAR_SINGLE_QUOTATION &&
                 pRsltLeft->strVal [ pRsltLeft->strVal.length ( ) - 1 ] == CHAR_SINGLE_QUOTATION )
            {
                userFuncs.GetStringSingleQuotationsBothSidesRemoved ( pRsltLeft->strVal );
                userFuncs.GetStringSingleQuotationsBothSidesRemoved ( pRsltLeft->expressionResult.strResult );
            }
            if ( pRsltRight->strVal [ 0 ] == CHAR_SINGLE_QUOTATION &&
                 pRsltRight->strVal [ pRsltRight->strVal.length ( ) - 1 ] == CHAR_SINGLE_QUOTATION )
            {
                userFuncs.GetStringSingleQuotationsBothSidesRemoved ( pRsltRight->strVal );
                userFuncs.GetStringSingleQuotationsBothSidesRemoved ( pRsltRight->expressionResult.strResult );
            }

            if ( root->nType == NODE_COMPARE_OPERATOR )
            {
                RemoveQuotationsOfPlaceHolder ( pRsltLeft );
                RemoveQuotationsOfPlaceHolder ( pRsltRight );
            }

            EvaluateStringCondition ( root, pRsltLeft, pRsltRight );
        }
        else if ( pRsltLeft->expressionResult.nResultType == NODE_NUMBER && pRsltRight->expressionResult.nResultType == NODE_NUMBER )
        {
            EvaluateNumericCondition ( root, pRsltLeft, pRsltRight );
        }
        else if ( pRsltLeft->expressionResult.nResultType == NODE_BOOL && pRsltRight->expressionResult.nResultType == NODE_BOOL )
        {
            EvaluateBoolCondition ( root, pRsltLeft, pRsltRight );
        }
    }
}

///////////////////////////////////////////////////////////////////////////////
int ExpressionTree::GetDepth()
{
    int nDepth =  GetDepth(root_node);
    return nDepth;
}

///////////////////////////////////////////////////////////////////////////////
int ExpressionTree::GetDepth(expression_node* root)
{   
    if (root == NULL || root->nType == NODE_EMPTY)
    {
        return 0;
    }

    int nMaxDepth = GetDepth(root->left);

    //right and the other arguments of a function
    expression_node* pArg = root->right;
    while (pArg != NULL)
    {
        int nArgDepth = GetDepth(pArg);
        if (nArgDepth > nMaxDepth)
        {
            nMaxDepth = nArgDepth;
        }
        pArg = pArg->rightSiblingForMore2funcArgs;
    }

    return nMaxDepth + 1;
}

///////////////////////////////////////////////////////////////////////////////
void ExpressionTree::EvaluateConditionNonRecursive(expression_node *root)
{
    stack<expression_node*> s;

    while (root != NULL || !s.empty())
    {
        if (root != NULL) //left node push
        {
            s.push(root);
            root = root->left;
            continue;
        }

        while (!s.empty() && s.top()->right == root) //right node pop
        {
            root = s.top();
            s.pop();
           
            if (root->left && root->right)
            {  
                expression_node* pSibling = root->right->rightSiblingForMore2funcArgs;
                while (pSibling != NULL)
                {
                    EvaluateConditionNonRecursive(pSibling);
                    pSibling = pSibling->rightSiblingForMore2funcArgs;
                }
               
                EvaluateLogic(root, root->left, root->right );
                
            }           
        }

        root = s.empty() ? NULL : s.top()->right;
    }
}

///////////////////////////////////////////////////////////////////////////////
void ExpressionTree::EvaluateSingleOperand(expression_node *root)
{
    // 5 , 'abc' , :$ph1
    SetRealPlaceHolderValue(root);

    if (root->strVal[0] == CHAR_SINGLE_QUOTATION)
    {
        userFuncs.GetStringSingleQuotationsBothSidesRemoved(root->strVal);
        userFuncs.GetStringSingleQuotationsBothSidesRemoved(root->expressionResult.strResult);
    }

    root->expressionResult.bResult = (root->expressionResult.nResultType == NODE_NUMBER ||
                                      root->expressionResult.nResultType == NODE_LITERAL);
}

///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::EvaluateExpression()
{        
    if (root_node == NULL)
    {
        return false;
    }

    if (root_node->left == NULL && root_node->right == NULL)
    {
        EvaluateSingleOperand(root_node);
        return root_node->expressionResult.bResult;
    }

    EvaluateConditionNonRecursive(root_node); 
                
    return root_node->expressionResult.bResult;
}

///////////////////////////////////////////////////////////////////////////////
expression_result* ExpressionTree::GetResult()
{    
    if (root_node == NULL)
    {
        return NULL;
    }

    return & root_node->expressionResult; 
}

///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::SetNumberFloatValueOfPlaceHolder(int nPos, float nVal)   //using placeholder 20140314
{
    if ( nPos < 1 || nPos - 1 >= MAX_PLACE_HOLDER  )
    {
        return false;
    }
    placeHolderArray [ nPos - 1 ].SetDataType ( NODE_NUMBER, NUMBER_FLOAT );
    placeHolderArray [ nPos - 1 ].SetNumberFloatData ( nVal );
    
    return true;
}


///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::SetNumberLongValueOfPlaceHolder(int nPos, long nVal)   //using placeholder 20140314
{
    if ( nPos < 1 || nPos - 1 >= MAX_PLACE_HOLDER  )
    {
        return false;
    }

    placeHolderArray [ nPos - 1 ].SetDataType ( NODE_NUMBER, NUMBER_LONG );
    placeHolderArray [ nPos - 1 ].SetNumberLongData ( nVal );

    return true;
}


///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::RegisterFunction(const char* strFuncName, int nDetailedReturnType, 
                                      const vector<int>& vecArgTypes, const USER_FUNCTION& userFunction)
{
    return userFuncs.RegisterFunction(strFuncName, nDetailedReturnType, vecArgTypes, userFunction);
}

///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::SetStringValueOfPlaceHolder(int nPos, const char* strVal) //using placeholder
{
    if ( nPos < 1 || nPos - 1 >= MAX_PLACE_HOLDER  )
    {
        return false;
    }

    if ( strVal == NULL )
    {
        return false;
    }

    placeHolderArray [ nPos - 1 ].SetDataType(NODE_LITERAL, LITERAL);
    placeHolderArray [ nPos - 1 ].SetStringData ( strVal );
    
    return true;
}

///////////////////////////////////////////////////////////////////////////////
bool ExpressionTree::BuildExpressionTree()
{    
    nDepthOfTree = 0;    
    DeleteExpressionTree(root_node);

    stack<expression_node*> treeNodeStack;
    stack<expression_node*> funcArgsNodeStack;

    for (vector<ItemTokenInfo>::iterator it = vecPostfixResult.begin(); it != vecPostfixResult.end(); ++it)
    {   
        //-------------------------------------------------------
        if (IsUserFunction(&(*it)))
        {            
            int nArgCnt = it->userFuncInfo.ntotalInputArgCnt;
                                    
            if (nArgCnt == 0)
            {
                expression_node* node = CreateTreeNode();
                expression_node* nodeEmptyR = CreateTreeNode(); //empty node
                expression_node* nodeEmptyL = CreateTreeNode(); //empty node   
                nodeEmptyR->nType = NODE_EMPTY;
                nodeEmptyL->nType = NODE_EMPTY;
                                
                node->right = nodeEmptyR;
                node->left = nodeEmptyL;
                
                node->nType = it->nType;
                node->nDetailedType = it->nDetailedType;
                node->expressionResult.nResultType = it->nType;
                node->expressionResult.nResultDetailedType = it->nDetailedType;

                memcpy(&node->userFuncInfo, &it->userFuncInfo, sizeof(node->userFuncInfo));
                treeNodeStack.push(node);
            }
            else if (nArgCnt == 1)
            {
                int nArgType = it->userFuncInfo.nFuncArgsTypes[0];
                if (treeNodeStack.empty()) //20140314
                {                    
                    cout << "ERROR : Wrong Expression!!\n";
                    return false;
                }
                expression_node* nodeStack = treeNodeStack.top(); 
                                
                if (FUNC_ARG_STR == nArgType)
                {
                    userFuncs.GetStringSingleQuotationsBothSidesRemoved(nodeStack->strVal);
                    userFuncs.GetStringSingleQuotationsBothSidesRemoved ( nodeStack->expressionResult.strResult  );
                }
                
                treeNodeStack.pop();

                expression_node* nodeEmpty = CreateTreeNode(); //empty node   
                nodeEmpty->nType = NODE_EMPTY;
                expression_node* node = CreateTreeNode();                
                node->left = nodeStack ;
                node->right = nodeEmpty;
                
                node->nType = it->nType;
                node->nDetailedType = it->nDetailedType;
                node->expressionResult.nResultType = it->nType;
                node->expressionResult.nResultDetailedType = it->nDetailedType;
                
                memcpy(&node->userFuncInfo, &it->userFuncInfo, sizeof(node->userFuncInfo));
                treeNodeStack.push(node);
            }
            else if (nArgCnt == 2)
            {                
                int nArgType = it->userFuncInfo.nFuncArgsTypes[1];  // 1
                if (treeNodeStack.empty()) //20140314
                {
                    //Error!!!
                    cout << "ERROR : Wrong Expression!!\n";
                    return false;
                }
                expression_node* nodeArgR = treeNodeStack.top();
                
                if (FUNC_ARG_STR == nArgType)
                {
                    userFuncs.GetStringSingleQuotationsBothSidesRemoved(nodeArgR->strVal);
                    userFuncs.GetStringSingleQuotationsBothSidesRemoved ( nodeArgR->expressionResult.strResult );
                }
                treeNodeStack.pop();

                nArgType = it->userFuncInfo.nFuncArgsTypes[0];  
                if (treeNodeStack.empty()) //20140314
                {
                    //Error!!!
                    cout << "ERROR : Wrong Expression!!\n";
                    return false;
                }
                expression_node* nodeArgL = treeNodeStack.top();                
                if (FUNC_ARG_STR == nArgType)
                {
                    userFuncs.GetStringSingleQuotationsBothSidesRemoved(nodeArgL->strVal);
                    userFuncs.GetStringSingleQuotationsBothSidesRemoved ( nodeArgL->expressionResult.strResult );
                }                
                treeNodeStack.pop();
                
                expression_node* node = CreateTreeNode();
                node->right = nodeArgR; //스택에서 먼저 나온것이 오른쪽. 
                node->left = nodeArgL;
                
                node->nType = it->nType;
                node->nDetailedType = it->nDetailedType;
                node->expressionResult.nResultType = it->nType;
                node->expressionResult.nResultDetailedType = it->nDetailedType;

                memcpy(&node->userFuncInfo, &it->userFuncInfo, sizeof(node->userFuncInfo));
                treeNodeStack.push(node);
            }
            else if (nArgCnt > 2)
            {                                   
                expression_node* node = CreateTreeNode();   
                expression_node* nodeRight = NULL;
                                                
                for (int i = 0; i < nArgCnt; i++)
                {
                    int nArgType = it->userFuncInfo.nFuncArgsTypes[nArgCnt -i -1]; //args type XXX 
                    
                    //'1','2','3' 경우 '3','2',1' 순서로 pop
                    //         StrCat3 
                    //   '1'             '2','3'

                    if (i == nArgCnt - 1) // last pop -> left
                    {                        
                        if (treeNodeStack.empty()) //20140314
                        {
                            //Error!!!
                            cout << "ERROR : Wrong Expression!!\n";
                            return false;
                        }
                        expression_node* nodeLeft = treeNodeStack.top();
                        treeNodeStack.pop();                        
                        if (FUNC_ARG_STR == nArgType)
                        {
                            userFuncs.GetStringSingleQuotationsBothSidesRemoved(nodeLeft->strVal);
                            userFuncs.GetStringSingleQuotationsBothSidesRemoved ( nodeLeft->expressionResult.strResult );
                        }
                        node->left = nodeLeft;
                    }
                    else if (i == nArgCnt - 2) // right
                    {                    
                        if (treeNodeStack.empty()) //20140314
                        {
                            //Error!!!
                            cout << "ERROR : Wrong Expression!!\n";
                            return false;
                        }
                        nodeRight = treeNodeStack.top();
                        treeNodeStack.pop();                        
                        if (FUNC_ARG_STR == nArgType)
                        {
                            userFuncs.GetStringSingleQuotationsBothSidesRemoved(nodeRight->strVal);
                            userFuncs.GetStringSingleQuotationsBothSidesRemoved ( nodeRight->expressionResult.strResult );
                        }
                    }
                    else
                    {
                        if (treeNodeStack.empty()) //20140314
                        {
                            //Error!!!
                            cout << "ERROR : Wrong Expression!!\n";
                            return false;
                        }
                        expression_node* nodeForMore2Args = treeNodeStack.top();
                        treeNodeStack.pop();                        
                        if (FUNC_ARG_STR == nArgType)
                        {
                            userFuncs.GetStringSingleQuotationsBothSidesRemoved(nodeForMore2Args->strVal);
                            userFuncs.GetStringSingleQuotationsBothSidesRemoved ( nodeForMore2Args->expressionResult.strResult );
                        }
                        funcArgsNodeStack.push(nodeForMore2Args);
                    }
                   
                }//for
                                
                expression_node* nodePosForFuncArgs = NULL;
                while (!funcArgsNodeStack.empty() ) 
                {
                    if (nodePosForFuncArgs == NULL)
                    {
                        nodePosForFuncArgs = nodeRight->rightSiblingForMore2funcArgs = funcArgsNodeStack.top();
                    }
                    else
                    {
                        nodePosForFuncArgs->rightSiblingForMore2funcArgs = CreateTreeNode();
                        nodePosForFuncArgs->rightSiblingForMore2funcArgs = funcArgsNodeStack.top();
                        nodePosForFuncArgs = nodePosForFuncArgs->rightSiblingForMore2funcArgs;
                    }

                    funcArgsNodeStack.pop();
                }
                                
                node->right = nodeRight;
                
                node->nType = it->nType;
                node->nDetailedType = it->nDetailedType;
                node->expressionResult.nResultType = it->nType;
                node->expressionResult.nResultDetailedType = it->nDetailedType;

                memcpy(&node->userFuncInfo, &it->userFuncInfo, sizeof(node->userFuncInfo));
                treeNodeStack.push(node);
                
            }   
        }
        //-------------------------------------------------------
        else if (IsOperand(&(*it)))
        {
            expression_node* node = CreateTreeNode();
            
            if (NODE_NUMBER == it->nType)
            {                
                if (NUMBER_LONG == it->nDetailedType)
                {
                    node-> nLongValue = atol(it->strValue.c_str());
                    node->expressionResult.nResultLong = node->nLongValue;
                }
                else if (NUMBER_FLOAT == it->nDetailedType)
                {
                    node-> nFloatValue = (float)atof(it->strValue.c_str());
                    node->expressionResult.nResultFloat = node->nFloatValue;
                }
                else
                {
                    cout << "Error \n";                    
                }                
            }
            else 
            {
                node->strVal = it->strValue;
                node->expressionResult.strResult = it->strValue;
            }
            
            node->nType = it->nType;
            node->nDetailedType = it->nDetailedType;
            node->expressionResult.nResultType = it->nType;
            node->expressionResult.nResultDetailedType = it->nDetailedType;
                        
            treeNodeStack.push(node);
        }
        //-------------------------------------------------------
        else if (IsOperator(&(*it)))
        {
            if (treeNodeStack.empty()) //2-14-314
            {                
                return false;
            }
            
            expression_node* node1 = treeNodeStack.top();
            treeNodeStack.pop();

            if (treeNodeStack.empty()) //2-14-314
            {                
                return false;
            }

            expression_node* node2 = treeNodeStack.top();
            treeNodeStack.pop();

            expression_node* node = CreateTreeNode();
            node->right = node1;  
            node->left = node2;

            node->nType = it->nType;
            node->nDetailedType = it->nDetailedType;
            node->expressionResult.nResultType = it->nType;
            node->expressionResult.nResultDetailedType = it->nDetailedType;

            treeNodeStack.push(node);
        }
        else
        {
            cout << "-- Not Operator/Operand" << "\n";
        }
    }

    if (treeNodeStack.empty()) //20140314
    {        
        cout << "ERROR : Wrong Expression!!\n";
        return false;
    }
    root_node = treeNodeStack.top();
    treeNodeStack.pop();

    return true;
}


///////////////////////////////////////////////////////////////////////////////
void ExpressionTree::DeleteExpressionTree(expression_node* root)
{       
    /*
    if (root == NULL)
    {
        return;
    }
  
    if (root->right && root->right->rightSiblingForMore2funcArgs)
    {
        DeleteExpressionTree(root->right->rightSiblingForMore2funcArgs);
    }
        
    if (root->left)
    {
        DeleteExpressionTree(root->left);
    }
        
    if (root->right)
    {
        DeleteExpressionTree(root->right);
    }   
       
    //cout << "Delete: nType=" << NodeTypeDesc[root->nType] << " / nDetailedType=" << DetailedTypeDesc[root->nDetailedType] << "/" << root->expressionResult.strResult << "/" << root->expressionResult.nResultLong << "\n";
    delete root;
    root = NULL; 
    */

    while (!treeNodeMemRepository.empty() )
    {
        expression_node* pDelete = treeNodeMemRepository.top();
        treeNodeMemRepository.pop();

        delete pDelete;
        pDelete = NULL;

        --memStatus;
    }

    root_node = NULL;
}
