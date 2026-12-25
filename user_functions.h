#ifndef	_USER_FUNCTIONS_H_
#define	_USER_FUNCTIONS_H_

#include <map>
#include <vector>
#include <iostream>
#include "expression_tree_common.h"

using namespace std;

class CUserFunctions
{
private:    
    MAP_USER_FUNC mapFuncDefinitions;
    map<string, USER_FUNCTION> mapRegisteredFunctions;
    bool    InvokeRegisteredFunction(expression_node* pRoot);
    bool    Initialize();
    void    InsertMap(int nRtnType, int nRtnTypeDetailed, const char* strFuncName, int nArgCnt, ...);
    int     StrLen(const char* str);
    int     SumInt(int n1, int n2);
    int     SumInt3(int n1, int n2, int n3);
    int     SumInt4(int n1, int n2, int n3, int n4);
    float   SumFloat(float n1, float n2);
    long    AsciiToInt(const char* str);
    string  StrCat(const string& str1, const string& str2);
    bool    GetBool(bool bCondition) { return bCondition;  };

    //functions for test ----------------
    string  StrCat3(const string& str1, const string& str2, const string& str3);
    string  StrCat4(const string& str1, const string& str2, const string& str3, const string& str4);
    int     GetInt100() {  return 100;  };
    char*   GetStrPlus100(int nCnt);
    char*   GetStrSumAndPlus100(int nVal1, int nVal2);
    char*   GetStrSum(int nVal1, const char* szVal2);
    char*   GetStrSum3(int nVal1, const char* szVal2, int nVal3);
    bool    testBool(int nVal1, const char* szVal2, bool boolFlag);
    bool    testBool2(int nVal, bool boolFlag);
    //functions for test ----------------

protected:    
    char szReturn[1024];

public:
    CUserFunctions();
    ~CUserFunctions();
    
    bool GetStringSingleQuotationsBothSidesRemoved(string& strExpression);
    bool IsThisUserFunction(const char* strFuncName,  IT_MAP_USER_FUNC& itFound);    
       
    bool RegisterFunction(const char* strFuncName, int nDetailedReturnType, 
                          const vector<int>& vecArgTypes, const USER_FUNCTION& userFunction);

    bool InvokeUserFunction(expression_node* pRoot, expression_node* pFuncArgLeft, expression_node* pFuncArgRight);
};
#endif

