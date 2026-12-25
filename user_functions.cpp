#include "user_functions.h"
#include "expression_tree.h"
#include <stdarg.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include<iostream>
using namespace std;

//--------------------------------------------------------------------------
CUserFunctions::CUserFunctions()
{
    memset(&szReturn, 0x00, sizeof(szReturn));
    Initialize();
}

//--------------------------------------------------------------------------
CUserFunctions::~CUserFunctions()
{

}

void CUserFunctions::InsertMap(int nRtnType, int nRtnTypeDetailed, const char* strFuncName, int nArgCnt, ...)
{
    SFuncDefInfo funcDef;    
    strcpy(funcDef.strFuncName, strFuncName );
    funcDef.nReturnType = nRtnType;
    funcDef.nDetailedReturnType = nRtnTypeDetailed;
    funcDef.ntotalInputArgCnt = nArgCnt;
    
    va_list arguments;            
    va_start(arguments, nArgCnt); 
    for (int x = 0; x < nArgCnt; x++)
    {
        int nVar = va_arg(arguments, int);
        funcDef.nFuncArgsTypes[x] = nVar;
    }
    va_end(arguments);  
    mapFuncDefinitions.insert(VT_MAP_USER_FUNC(string(strFuncName), funcDef));
}

bool CUserFunctions::Initialize()
{    
    InsertMap(FUNC_RTN_NUM, FUNC_RTN_DETAILED_LONG, "SumInt", 2, FUNC_ARG_NUM, FUNC_ARG_NUM);
    InsertMap(FUNC_RTN_NUM, FUNC_RTN_DETAILED_LONG, "SumInt3", 3, FUNC_ARG_NUM, FUNC_ARG_NUM, FUNC_ARG_NUM);
    InsertMap(FUNC_RTN_NUM, FUNC_RTN_DETAILED_LONG, "SumInt4", 4, FUNC_ARG_NUM, FUNC_ARG_NUM, FUNC_ARG_NUM, FUNC_ARG_NUM);
    InsertMap(FUNC_RTN_NUM, FUNC_RTN_DETAILED_FLOAT, "SumFloat", 2, FUNC_ARG_FLOAT, FUNC_ARG_FLOAT);
    InsertMap(FUNC_RTN_NUM, FUNC_RTN_DETAILED_LONG, "StrLen", 1, FUNC_ARG_STR);
    InsertMap(FUNC_RTN_NUM, FUNC_RTN_DETAILED_LONG, "AsciiToInt", 1, FUNC_ARG_STR);
    InsertMap(FUNC_RTN_STR, FUNC_RTN_DETAILED_STR,"StrCat", 2, FUNC_ARG_STR, FUNC_ARG_STR);

    InsertMap(FUNC_RTN_STR, FUNC_RTN_DETAILED_STR,"StrCat3", 3, FUNC_ARG_STR, FUNC_ARG_STR, FUNC_ARG_STR); //test
    InsertMap(FUNC_RTN_STR, FUNC_RTN_DETAILED_STR,"StrCat4", 4, FUNC_ARG_STR, FUNC_ARG_STR, FUNC_ARG_STR, FUNC_ARG_STR);

    InsertMap(FUNC_RTN_NUM, FUNC_RTN_DETAILED_LONG, "GetInt100", 0, FUNC_ARG_NONE);
    InsertMap(FUNC_RTN_STR, FUNC_RTN_DETAILED_STR,"GetStrPlus100", 1, FUNC_ARG_NUM);
    InsertMap(FUNC_RTN_STR, FUNC_RTN_DETAILED_STR,"GetStrSumAndPlus100", 2, FUNC_ARG_NUM, FUNC_ARG_NUM);
    InsertMap(FUNC_RTN_STR, FUNC_RTN_DETAILED_STR, "GetStrSum", 2, FUNC_ARG_NUM, FUNC_ARG_STR);
    InsertMap(FUNC_RTN_STR, FUNC_RTN_DETAILED_STR, "GetStrSum3", 3, FUNC_ARG_NUM, FUNC_ARG_STR, FUNC_ARG_NUM);
    InsertMap(FUNC_RTN_BOOL, FUNC_RTN_DETAILED_BOOL, "GetBool", 1, FUNC_ARG_BOOL);
    InsertMap(FUNC_RTN_BOOL, FUNC_RTN_DETAILED_BOOL,"testBool", 3, FUNC_ARG_NUM, FUNC_ARG_STR, FUNC_ARG_BOOL);
    InsertMap(FUNC_RTN_BOOL, FUNC_RTN_DETAILED_BOOL,"testBool2", 2, FUNC_ARG_NUM, FUNC_ARG_BOOL);
    
    
        
    return true;
}


bool CUserFunctions::IsThisUserFunction(const char* strFuncName, IT_MAP_USER_FUNC& itFound)
{
    itFound = mapFuncDefinitions.find(strFuncName);
    if (itFound != mapFuncDefinitions.end())
    {
        return true;
    }
        
    return false;
}

//remove single quotations both sides
bool CUserFunctions::GetStringSingleQuotationsBothSidesRemoved(string& strExpression)
{    
    size_t nStart = strExpression.find('\'');
    if (nStart == string::npos)
    {
        //cout << "no single quot :" << strExpression << endl;
        return false;
    }

    size_t nEnd = strExpression.find('\'', nStart + 1);
    if (nEnd == string::npos)
    {
        //cout << "no single quot :" << strExpression << endl;
        return false;
    }    
    strExpression = strExpression.substr(nStart + 1, nEnd - nStart - 1);

    return true;
}


///////////////////////////////////////////////////////////////////////////////
bool CUserFunctions::InvokeUserFunction(expression_node* pRoot, 
                    expression_node* pFuncArgLeft, //(array)첫번째 함수인자 
                    expression_node* pFuncArgRight //(array)두번째부터                     
                    )
{
    //cout << "InvokeUserFunction " << endl;
    if (strcmp(pRoot->userFuncInfo.strFuncName, "StrCat") == 0) //2 arg
    {
        pRoot->expressionResult.strResult = StrCat ( pFuncArgLeft->expressionResult.strResult,
                                          pFuncArgRight->expressionResult.strResult );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "StrCat3") == 0) //3 arg
    {
        pRoot->expressionResult.strResult = StrCat3 ( pFuncArgLeft->expressionResult.strResult,
                                           pFuncArgRight->expressionResult.strResult,
                                           pFuncArgRight->rightSiblingForMore2funcArgs->expressionResult.strResult );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "StrCat4") == 0) //4 arg
    {
        pRoot->expressionResult.strResult = StrCat4 ( pFuncArgLeft->expressionResult.strResult,
                                           pFuncArgRight->expressionResult.strResult,
                                           pFuncArgRight->rightSiblingForMore2funcArgs->expressionResult.strResult,
                                           pFuncArgRight->rightSiblingForMore2funcArgs->rightSiblingForMore2funcArgs->expressionResult.strResult );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "StrLen") == 0)
    {        
        pRoot->expressionResult.nResultLong = StrLen(pFuncArgLeft->expressionResult.strResult.c_str());
    }

    else if (strcmp(pRoot->userFuncInfo.strFuncName, "SumInt") == 0)
    {
        pRoot->expressionResult.nResultLong = SumInt(pFuncArgLeft->expressionResult.nResultLong,
                                                      pFuncArgRight->expressionResult.nResultLong );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "SumInt3") == 0)
    {        
        pRoot->expressionResult.nResultLong = SumInt3(
            pFuncArgLeft->expressionResult.nResultLong,
            pFuncArgRight->expressionResult.nResultLong,
            pFuncArgRight->rightSiblingForMore2funcArgs->expressionResult.nResultLong );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "SumInt4") == 0)
    {        
        pRoot->expressionResult.nResultLong = 
            SumInt4 ( pFuncArgLeft->expressionResult.nResultLong,
                      pFuncArgRight->expressionResult.nResultLong,
                      pFuncArgRight->rightSiblingForMore2funcArgs->expressionResult.nResultLong,
                      pFuncArgRight->rightSiblingForMore2funcArgs->rightSiblingForMore2funcArgs->expressionResult.nResultLong
            );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "SumFloat") == 0)
    {
        pRoot->expressionResult.nResultFloat = SumFloat(pFuncArgLeft->expressionResult.nResultFloat,
                                                        pFuncArgRight->expressionResult.nResultFloat );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "AsciiToInt") == 0)
    {
        pRoot->expressionResult.nResultLong = AsciiToInt ( pFuncArgLeft->expressionResult.strResult.c_str() );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "GetInt100") == 0)
    {
        pRoot->expressionResult.nResultLong = GetInt100();
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "GetStrPlus100") == 0)
    {
        pRoot->expressionResult.strResult = GetStrPlus100 ( pFuncArgLeft->expressionResult.nResultLong );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "GetStrSumAndPlus100") == 0)
    {
        pRoot->expressionResult.strResult = GetStrSumAndPlus100 ( pFuncArgLeft->expressionResult.nResultLong,
            pFuncArgRight->expressionResult.nResultLong );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "GetStrSum") == 0)
    {
        pRoot->expressionResult.strResult = GetStrSum ( pFuncArgLeft->expressionResult.nResultLong,
            pFuncArgRight->expressionResult.strResult.c_str() );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "GetStrSum3") == 0)
    {        
        pRoot->expressionResult.strResult = GetStrSum3 ( pFuncArgLeft->expressionResult.nResultLong,
            pFuncArgRight->expressionResult.strResult.c_str(), pFuncArgRight->rightSiblingForMore2funcArgs->expressionResult.nResultLong );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "GetBool") == 0)
    {        
        pRoot->expressionResult.bResult = GetBool(pFuncArgLeft->expressionResult.bResult);
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "testBool") == 0)
    {        
        pRoot->expressionResult.bResult = testBool ( pFuncArgLeft->expressionResult.nResultLong, 
                                                     pFuncArgRight->expressionResult.strResult.c_str(), 
                                                     pFuncArgRight->rightSiblingForMore2funcArgs->expressionResult.bResult );
    }
    else if (strcmp(pRoot->userFuncInfo.strFuncName, "testBool2") == 0)
    {                
        pRoot->expressionResult.bResult = testBool2 ( pFuncArgLeft->expressionResult.nResultLong, 
                                                      pFuncArgRight->expressionResult.bResult );
    }
    else
    {
        return InvokeRegisteredFunction(pRoot);
    }

    return true;
}

///////////////////////////////////////////////////////////////////////////////
bool CUserFunctions::InvokeRegisteredFunction(expression_node* pRoot)
{
    map<string, USER_FUNCTION>::iterator itFound = mapRegisteredFunctions.find(pRoot->userFuncInfo.strFuncName);
    if (itFound == mapRegisteredFunctions.end())
    {
        return false;
    }

    vector<const expression_result*> args;
    expression_node* pArg = pRoot->left;
    for (int i = 0; i < pRoot->userFuncInfo.ntotalInputArgCnt; i++)
    {
        args.push_back(&pArg->expressionResult);
        pArg = (i == 0) ? pRoot->right : pArg->rightSiblingForMore2funcArgs;
    }

    return itFound->second(args, pRoot->expressionResult);
}

///////////////////////////////////////////////////////////////////////////////
bool CUserFunctions::RegisterFunction(const char* strFuncName, int nDetailedReturnType, 
                                      const vector<int>& vecArgTypes, const USER_FUNCTION& userFunction)
{
    if (strFuncName == NULL || !userFunction || vecArgTypes.size() > MAX_FUNC_ARG_CNT)
    {
        return false;
    }

    //name : A-Z a-z 0-9 _ (can not start with number)
    size_t nNameLen = strlen(strFuncName);
    if (nNameLen == 0 || nNameLen > MAX_FUNC_NAME_LEN || (strFuncName[0] >= '0' && strFuncName[0] <= '9'))
    {
        return false;
    }
    for (size_t i = 0; i < nNameLen; i++)
    {
        char ch = strFuncName[i];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_'))
        {
            return false;
        }
    }

    SFuncDefInfo funcDef;
    switch (nDetailedReturnType)
    {
    case FUNC_RTN_DETAILED_LONG:
    case FUNC_RTN_DETAILED_FLOAT:
        funcDef.nReturnType = FUNC_RTN_NUM;
        break;
    case FUNC_RTN_DETAILED_STR:
        funcDef.nReturnType = FUNC_RTN_STR;
        break;
    case FUNC_RTN_DETAILED_BOOL:
        funcDef.nReturnType = FUNC_RTN_BOOL;
        break;
    default:
        return false;
    }

    strcpy(funcDef.strFuncName, strFuncName);
    funcDef.nDetailedReturnType = nDetailedReturnType;
    funcDef.ntotalInputArgCnt = (int)vecArgTypes.size();
    for (size_t i = 0; i < vecArgTypes.size(); i++)
    {
        if (vecArgTypes[i] <= FUNC_ARG_NONE || vecArgTypes[i] >= MAX_FUNC_ARG_TYPE)
        {
            return false;
        }
        funcDef.nFuncArgsTypes[i] = vecArgTypes[i];
    }

    if (!mapFuncDefinitions.insert(VT_MAP_USER_FUNC(string(strFuncName), funcDef)).second)
    {
        return false; //already exists
    }
    mapRegisteredFunctions[strFuncName] = userFunction;

    return true;
}

///////////////////////////////////////////////////////////////////////////////
char*   CUserFunctions::GetStrSum3(int nVal1, const char* szVal2, int nVal3)
{
    memset(&szReturn, 0x00, sizeof(szReturn));
    sprintf(szReturn, "%ld", nVal1 + atol(szVal2) + nVal3 );

    return szReturn;
}

///////////////////////////////////////////////////////////////////////////////
char*   CUserFunctions::GetStrSum(int nVal1, const char* szVal2)
{
    memset(&szReturn, 0x00, sizeof(szReturn));
    sprintf(szReturn, "%ld", nVal1 + atol(szVal2) );

    return szReturn;
}

///////////////////////////////////////////////////////////////////////////////
char*  CUserFunctions::GetStrSumAndPlus100(int nVal1, int nVal2)
{
    memset(&szReturn, 0x00, sizeof(szReturn));
    sprintf(szReturn, "%d", nVal1 + nVal2 + 100);

    return szReturn;
}

///////////////////////////////////////////////////////////////////////////////
char*  CUserFunctions::GetStrPlus100(int nCnt)
{
    memset(&szReturn, 0x00, sizeof(szReturn));
    sprintf(szReturn, "%d", nCnt + 100);
    
    return szReturn;
}

///////////////////////////////////////////////////////////////////////////////
bool CUserFunctions::testBool(int nVal1, const char* szVal2, bool boolFlag)
{
    if (boolFlag)
    {
        return true;
    }
    else
    {
        return false;
    }    
}

///////////////////////////////////////////////////////////////////////////////
bool CUserFunctions::testBool2(int nVal1,  bool boolFlag)
{
    if (boolFlag)
    {
        return true;
    }
    else
    {
        return false;
    }
}
///////////////////////////////////////////////////////////////////////////////
int CUserFunctions::StrLen(const char* str)
{
    return strlen(str);
}
///////////////////////////////////////////////////////////////////////////////
int CUserFunctions::SumInt(int n1, int n2)
{
    return n1 + n2;
}

///////////////////////////////////////////////////////////////////////////////
int CUserFunctions::SumInt3(int n1, int n2, int n3)
{
    return n1 + n2 + n3;
}
///////////////////////////////////////////////////////////////////////////////
int CUserFunctions::SumInt4(int n1, int n2, int n3, int n4)
{
    return n1 + n2 + n3 + n4;
}


///////////////////////////////////////////////////////////////////////////////
string CUserFunctions::StrCat(const string& str1, const string& str2)
{
    return str1 + str2;
}

///////////////////////////////////////////////////////////////////////////////
string CUserFunctions::StrCat3(const string& str1, const string& str2, const string& str3)
{
    return str1 + str2 + str3;
}

string CUserFunctions::StrCat4(const string& str1, const string& str2, const string& str3, const string& str4)
{
    return str1 + str2 + str3 + str4;
}

///////////////////////////////////////////////////////////////////////////////
float CUserFunctions::SumFloat(float n1, float n2)
{
    return n1 + n2;
}

///////////////////////////////////////////////////////////////////////////////
long CUserFunctions::AsciiToInt(const char* str)
{
    return atol(str);
}
