#ifndef	_COMMON_HEADER_H_
#define	_COMMON_HEADER_H_

#include <map>
#include <string>
#include <functional>
#include <vector>
#include <iostream>
#include <memory.h>

using namespace std;

#define MAX_PLACE_HOLDER 50
#define MAX_FUNC_NAME_LEN 49
#define MAX_FUNC_ARG_CNT 30

#define CASE_L_LONG      8
#define CASE_L_FLOAT     4
#define CASE_R_LONG      2
#define CASE_R_FLOAT     1

#define CASE_L_LONG_R_LONG    10
#define CASE_L_LONG_R_FLOAT   9
#define CASE_L_FLOAT_R_LONG   6
#define CASE_L_FLOAT_R_FLOAT  5

enum EnumFuncReturnType
{
    FUNC_RTN_NUM = 1,
    FUNC_RTN_STR,
    FUNC_RTN_BOOL,
    MAX_FUNC_RTN_TYPE
};

enum EnumFuncReturnDetailedType
{
    /*
    NUMBER_LONG,           //18
    NUMBER_FLOAT,          //19
    */

    FUNC_RTN_DETAILED_LONG = 18, //XXX token_parser.h
    FUNC_RTN_DETAILED_FLOAT,

    FUNC_RTN_DETAILED_STR, //TODO : this is useless..
    FUNC_RTN_DETAILED_BOOL,
    MAX_FUNC_RTN_DETAILED_TYPE
};

enum EnumFuncArgsType
{
    FUNC_ARG_NONE = 0,
    FUNC_ARG_NUM,
    FUNC_ARG_INT,
    FUNC_ARG_LONG_INT,
    FUNC_ARG_STR,
    FUNC_ARG_BOOL,
    FUNC_ARG_FLOAT,
    MAX_FUNC_ARG_TYPE
};

typedef struct _USER_FUNC_ARG
{
    int nArgType;
    union _variable_container_
    {
        bool    _bool;        
        long    _long;
        float   _float;
        char    _string[1024];
    } variable;

} USER_FUNC_ARG;


typedef struct _SFuncDefInfo
{
    char strFuncName[MAX_FUNC_NAME_LEN + 1];
    int nReturnType;
    int nDetailedReturnType;
    int ntotalInputArgCnt;
    int nFuncArgsTypes[MAX_FUNC_ARG_CNT]; // FUNC_ARG_NUM, FUNC_ARG_STR
        
    _SFuncDefInfo()
    {        
        memset(&strFuncName, 0x00, sizeof(strFuncName));
        nReturnType = -1;
        nDetailedReturnType = -1;
        ntotalInputArgCnt = -1;
        memset(&nFuncArgsTypes, -1, sizeof(nFuncArgsTypes));
    }

} SFuncDefInfo;

typedef map<string, SFuncDefInfo> MAP_USER_FUNC;
typedef MAP_USER_FUNC::iterator            IT_MAP_USER_FUNC;
typedef MAP_USER_FUNC::value_type          VT_MAP_USER_FUNC;
typedef pair<IT_MAP_USER_FUNC, bool>       PA_MAP_USER_FUNC;


///////////////////////////////////////////////////////////////////////////////
class PlaceHolderValue //20140314
{
public:
    PlaceHolderValue()
    {
        nPlaceHolderDataType = -1;
        nPlaceHolderDetailedDataType = -1;
        nLongValue  = -1;
        nFloatValue = -1.0;
    }
protected:
    int     nPlaceHolderDataType; 
    int     nPlaceHolderDetailedDataType; 
    long    nLongValue;
    float   nFloatValue;
    string  stringVal;

public:
    void SetDataType(int nDataType, int nDetailedDataType)
    {
        nPlaceHolderDataType = nDataType;
        nPlaceHolderDetailedDataType = nDetailedDataType;
    }

    int GetDataType() { return nPlaceHolderDataType;  }
    int GetDetailedDataType() { return nPlaceHolderDetailedDataType; }

    void SetStringData(const char* strData)
    {
        stringVal = strData;
    }

    const string& GetStringData()
    {
        return stringVal;
    }

    void SetNumberLongData(long  nVal)
    {
        nLongValue = nVal;
    }

    long GetNumberLongData()
    {
        return nLongValue ;
    }

    void SetNumberFloatData(float  nVal)
    {
        nFloatValue = nVal;
    }

    float GetNumberFloatData()
    {
        return nFloatValue;
    }
};

///////////////////////////////////////////////////////////////////////////////
typedef struct _expression_result_
{
    int    nResultType;
    int    nResultDetailedType;
    
    long   nResultLong;
    float  nResultFloat;    
    bool   bResult;
    string strResult;

    _expression_result_()
    {
        nResultType = -1;
        nResultDetailedType = -1;
        nResultLong = -1;
        nResultFloat = -1.0;
        bResult = false;        
    }
} expression_result;

///////////////////////////////////////////////////////////////////////////////
//function registered by RegisterFunction. returns false if evaluation fails.
typedef std::function<bool(const vector<const expression_result*>& args, expression_result& rslt)> USER_FUNCTION;

///////////////////////////////////////////////////////////////////////////////
struct expression_node
{
    //--------------------------------------
    //input or meta or function, operator info
    int    nType;
    int    nDetailedType;
    long   nLongValue;
    float  nFloatValue;                
    string strVal;    
    SFuncDefInfo userFuncInfo;//filled only if this is a function
    //--------------------------------------
    
    //--------------------------------------
    //result of operator, user function
    //initial value is same as input
    expression_result expressionResult; 
    //--------------------------------------
        
    expression_node *left;
    expression_node *right;
        
    //dynamic array for a function with more than 2 arguments.
    //if function has 4 args, left has arg1, right has arg2, 
    //right->siblingForMore2funcArgs has arg3 and 
    //right->siblingForMore2funcArgs->siblingForMore2funcArgs has arg4.
    expression_node* rightSiblingForMore2funcArgs;

    expression_node()
    {
        memset(&userFuncInfo, 0x00, sizeof(userFuncInfo));       
        nType = -1;
        nDetailedType = -1;        
        nLongValue = -1;
        nFloatValue = -1.0;

        rightSiblingForMore2funcArgs = NULL;
        left = NULL;
        right = NULL;
    }
};



#endif
