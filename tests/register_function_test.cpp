#include <gtest/gtest.h>
#include "expression_tree.h"
#include <algorithm>

typedef vector<const expression_result*> FUNC_ARGS;

///////////////////////////////////////////////////////////////////////////////
static bool Max(const FUNC_ARGS& args, expression_result& rslt)
{
    rslt.nResultLong = max(args[0]->nResultLong, args[1]->nResultLong);
    return true;
}

static bool Sum(const FUNC_ARGS& args, expression_result& rslt)
{
    rslt.nResultLong = 0;
    for (const expression_result* pArg : args)
    {
        rslt.nResultLong += pArg->nResultLong;
    }
    return true;
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegisterFunctionTest, FunctionPointerAndPlaceHolder)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.RegisterFunction("Max", FUNC_RTN_DETAILED_LONG, { FUNC_ARG_NUM, FUNC_ARG_NUM }, Max));
    ASSERT_TRUE(expTree.SetInfixExpression("Max(:$ph1, 10) + 1"));
    expTree.SetNumberLongValueOfPlaceHolder(1, 20);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(21, expTree.GetResult()->nResultLong);
    expTree.SetNumberLongValueOfPlaceHolder(1, 5);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(11, expTree.GetResult()->nResultLong);

    //it remains after new expression. nested, mixed with built-in functions
    ASSERT_TRUE(expTree.SetInfixExpression("SumInt(Max(1,Max(2,3)), Max(SumInt(2,2),1)*2)"));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(11, expTree.GetResult()->nResultLong);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegisterFunctionTest, ReturnTypes)
{
    ExpressionTree expTree;
    int nCallCnt = 0;
    ASSERT_TRUE(expTree.RegisterFunction("Half", FUNC_RTN_DETAILED_FLOAT, { FUNC_ARG_FLOAT },
        [&nCallCnt](const FUNC_ARGS& args, expression_result& rslt)
        {
            nCallCnt++;
            rslt.nResultFloat = args[0]->nResultFloat / 2;
            return true;
        }));
    ASSERT_TRUE(expTree.RegisterFunction("Quote", FUNC_RTN_DETAILED_STR, { FUNC_ARG_STR },
        [](const FUNC_ARGS& args, expression_result& rslt)
        {
            rslt.strResult = "[" + args[0]->strResult + "]";
            return true;
        }));
    ASSERT_TRUE(expTree.RegisterFunction("Not", FUNC_RTN_DETAILED_BOOL, { FUNC_ARG_BOOL },
        [](const FUNC_ARGS& args, expression_result& rslt)
        {
            rslt.bResult = !args[0]->bResult;
            return true;
        }));

    ASSERT_TRUE(expTree.SetInfixExpression("Half(3)"));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(NUMBER_FLOAT, expTree.GetResult()->nResultDetailedType);
    EXPECT_FLOAT_EQ(1.5f, expTree.GetResult()->nResultFloat);
    EXPECT_EQ(1, nCallCnt);

    ASSERT_TRUE(expTree.SetInfixExpression("Quote('a'+'b')+Quote(Quote('c'))"));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_STREQ("[ab][[c]]", expTree.GetResult()->strResult.c_str());

    ASSERT_TRUE(expTree.SetInfixExpression("Not(1=2) & 1=1"));
    EXPECT_TRUE(expTree.EvaluateExpression());
    ASSERT_TRUE(expTree.SetInfixExpression("Not(1=1)"));
    EXPECT_FALSE(expTree.EvaluateExpression());
    EXPECT_EQ(NODE_BOOL, expTree.GetResult()->nResultType);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegisterFunctionTest, ArgCount)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.RegisterFunction("Sum0", FUNC_RTN_DETAILED_LONG, {}, Sum));
    ASSERT_TRUE(expTree.RegisterFunction("Sum3", FUNC_RTN_DETAILED_LONG, vector<int>(3, FUNC_ARG_NUM), Sum));
    ASSERT_TRUE(expTree.RegisterFunction("Sum30", FUNC_RTN_DETAILED_LONG, vector<int>(30, FUNC_ARG_NUM), Sum));
    EXPECT_FALSE(expTree.RegisterFunction("Sum31", FUNC_RTN_DETAILED_LONG, vector<int>(31, FUNC_ARG_NUM), Sum));

    string strExp = "Sum0()+Sum3(1,1+1,3)+Sum30(1";
    for (int i = 2; i <= 30; i++)
    {
        strExp += "," + to_string(i);
    }
    ASSERT_TRUE(expTree.SetInfixExpression((strExp + ")").c_str()));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(6 + 465, expTree.GetResult()->nResultLong);

    EXPECT_FALSE(expTree.SetInfixExpression("Sum3(1,2)"));
    EXPECT_FALSE(expTree.SetInfixExpression("Sum0(1)"));
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegisterFunctionTest, ArgOrderAndType)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.RegisterFunction("Mix", FUNC_RTN_DETAILED_STR,
        { FUNC_ARG_STR, FUNC_ARG_NUM, FUNC_ARG_FLOAT, FUNC_ARG_BOOL },
        [](const FUNC_ARGS& args, expression_result& rslt)
        {
            rslt.strResult = args[0]->strResult + "/" + to_string(args[1]->nResultLong) + "/" +
                             to_string((int)(args[2]->nResultFloat * 10)) + "/" + (args[3]->bResult ? "T" : "F");
            return true;
        }));
    ASSERT_TRUE(expTree.SetInfixExpression("Mix('a', 1.9, 2.5, 1=1)"));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_STREQ("a/1/25/T", expTree.GetResult()->strResult.c_str());

    ASSERT_TRUE(expTree.SetInfixExpression("Mix(1, 1, 2, 1=1)"));
    EXPECT_FALSE(expTree.EvaluateExpression());
    EXPECT_EQ(NODE_UNKNOWN, expTree.GetResult()->nResultType);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegisterFunctionTest, FunctionFails)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.RegisterFunction("Positive", FUNC_RTN_DETAILED_LONG, { FUNC_ARG_NUM },
        [](const FUNC_ARGS& args, expression_result& rslt)
        {
            rslt.nResultLong = args[0]->nResultLong;
            rslt.nResultType = NODE_NUMBER; //should be ignored if it fails
            return args[0]->nResultLong > 0;
        }));
    ASSERT_TRUE(expTree.SetInfixExpression("Positive(:$ph1)"));
    expTree.SetNumberLongValueOfPlaceHolder(1, -1);
    EXPECT_FALSE(expTree.EvaluateExpression());
    EXPECT_EQ(NODE_UNKNOWN, expTree.GetResult()->nResultType);
    expTree.SetNumberLongValueOfPlaceHolder(1, 7);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(7, expTree.GetResult()->nResultLong);

    ASSERT_TRUE(expTree.SetInfixExpression("Positive(0)+1"));
    EXPECT_FALSE(expTree.EvaluateExpression());
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegisterFunctionTest, OnlyInRegisteredObject)
{
    ExpressionTree expTree1;
    ExpressionTree expTree2;
    ASSERT_TRUE(expTree1.RegisterFunction("Max", FUNC_RTN_DETAILED_LONG, { FUNC_ARG_NUM, FUNC_ARG_NUM }, Max));
    EXPECT_TRUE(expTree1.SetInfixExpression("Max(1,2)"));
    EXPECT_FALSE(expTree2.SetInfixExpression("Max(1,2)"));

    //the same name can be used for another function in another object
    EXPECT_TRUE(expTree2.RegisterFunction("Max", FUNC_RTN_DETAILED_LONG, { FUNC_ARG_NUM, FUNC_ARG_NUM }, Sum));
    ASSERT_TRUE(expTree2.SetInfixExpression("Max(1,2)"));
    EXPECT_TRUE(expTree1.EvaluateExpression());
    EXPECT_TRUE(expTree2.EvaluateExpression());
    EXPECT_EQ(2, expTree1.GetResult()->nResultLong);
    EXPECT_EQ(3, expTree2.GetResult()->nResultLong);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegisterFunctionTest, RegisterFail)
{
    ExpressionTree expTree;
    const vector<int> args(2, FUNC_ARG_NUM);

    //name
    const char* strNames[] = { NULL, "", "1Max", "Ma x", "Max(", "Max.1", "Ma-x", "[Max]", "\xEA\xB0\x80", "SumInt", "StrCat" };
    for (const char* strName : strNames)
    {
        SCOPED_TRACE(strName ? strName : "NULL");
        EXPECT_FALSE(expTree.RegisterFunction(strName, FUNC_RTN_DETAILED_LONG, args, Max));
    }
    EXPECT_FALSE(expTree.RegisterFunction(string(50, 'a').c_str(), FUNC_RTN_DETAILED_LONG, args, Max));
    EXPECT_TRUE(expTree.RegisterFunction(string(49, 'a').c_str(), FUNC_RTN_DETAILED_LONG, args, Max));
    EXPECT_TRUE(expTree.RegisterFunction("_Max_2", FUNC_RTN_DETAILED_LONG, args, Max));
    EXPECT_FALSE(expTree.RegisterFunction("_Max_2", FUNC_RTN_DETAILED_LONG, args, Sum));

    //type, function
    EXPECT_FALSE(expTree.RegisterFunction("Max", FUNC_RTN_NUM, args, Max));
    EXPECT_FALSE(expTree.RegisterFunction("Max", MAX_FUNC_RTN_DETAILED_TYPE, args, Max));
    EXPECT_FALSE(expTree.RegisterFunction("Max", FUNC_RTN_DETAILED_LONG, { FUNC_ARG_NUM, FUNC_ARG_NONE }, Max));
    EXPECT_FALSE(expTree.RegisterFunction("Max", FUNC_RTN_DETAILED_LONG, { FUNC_ARG_NUM, MAX_FUNC_ARG_TYPE }, Max));
    EXPECT_FALSE(expTree.RegisterFunction("Max", FUNC_RTN_DETAILED_LONG, args, USER_FUNCTION()));

    //failed registration leaves nothing
    EXPECT_FALSE(expTree.SetInfixExpression("Max(1,2)"));
    EXPECT_TRUE(expTree.RegisterFunction("Max", FUNC_RTN_DETAILED_LONG, args, Max));
    ASSERT_TRUE(expTree.SetInfixExpression("_Max_2(Max(1,2),1)"));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(2, expTree.GetResult()->nResultLong);
}
