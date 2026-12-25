#include <gtest/gtest.h>
#include "expression_tree.h"
#include <type_traits>
#include <limits.h>

///////////////////////////////////////////////////////////////////////////////
static void ExpectLong(const char* strExp, long nExpected)
{
    SCOPED_TRACE(strExp);
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(strExp));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(NUMBER_LONG, expTree.GetResult()->nResultDetailedType);
    EXPECT_EQ(nExpected, expTree.GetResult()->nResultLong);
}

static void ExpectString(const char* strExp, const char* strExpected)
{
    SCOPED_TRACE(strExp);
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(strExp));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_STREQ(strExpected, expTree.GetResult()->strResult.c_str());
}

static void ExpectBool(const char* strExp, bool bExpected)
{
    SCOPED_TRACE(strExp);
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(strExp));
    EXPECT_EQ(bExpected, expTree.EvaluateExpression());
    EXPECT_EQ(NODE_BOOL, expTree.GetResult()->nResultType);
}

static void ExpectWrongExpression(const char* strExp)
{
    SCOPED_TRACE(strExp);
    ExpressionTree expTree;
    EXPECT_FALSE(expTree.SetInfixExpression(strExp));
    EXPECT_FALSE(expTree.EvaluateExpression());
}

//valid expression, but it can not be evaluated
static void ExpectEvaluationFail(const char* strExp)
{
    SCOPED_TRACE(strExp);
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(strExp));
    EXPECT_FALSE(expTree.EvaluateExpression());
    EXPECT_EQ(NODE_UNKNOWN, expTree.GetResult()->nResultType);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, SignedNumber)
{
    ExpectLong("3 * - 2", -6);
    ExpectLong("- 5 + 1", -4);
    ExpectLong("1 - - 1", 2);
    ExpectLong("1-1", 0);
    ExpectLong("(3)-1", 2);
    ExpectLong("StrLen('abc')-1", 2);
    ExpectBool("0 > -1", true);
    ExpectBool("1 = -1", false);
    ExpectBool("-1=-1", true);
    ExpectBool("-2 <= -1 & 1 != -1 & 1 <> -1 & 0 >= -1", true);
    ExpectBool("-1 < +1", true);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, SignAfterPlaceHolder)
{
    const char* strExps[] = { ":$ph1-1", ":$ph1 - 1", ":$ph1+-1", "-1+:$ph1" };
    for (const char* strExp : strExps)
    {
        SCOPED_TRACE(strExp);
        ExpressionTree expTree;
        ASSERT_TRUE(expTree.SetInfixExpression(strExp));
        expTree.SetNumberLongValueOfPlaceHolder(1, 10);
        EXPECT_TRUE(expTree.EvaluateExpression());
        EXPECT_EQ(9, expTree.GetResult()->nResultLong);
    }
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, ParenthesisInFunctionArgs)
{
    ExpectLong("SumInt((1+2)*2, 5)", 11);
    ExpectLong("SumInt(5, (1+2)*2)", 11);
    ExpectLong("SumInt(((1+2))*(2+1), SumInt((1),(2))*2)", 15);
    ExpectLong("(SumInt((1+2)*2, 5)+1)*2", 24);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, MoreThan2FunctionArgs)
{
    ExpectLong("SumInt4(1,2,3,1+1)", 8);
    ExpectLong("SumInt4(1,2,1+1,1+1)", 7);
    ExpectLong("SumInt4(1+1,1+1,1+1,SumInt4(1,1,1,1+1))", 11);
    ExpectString("StrCat3('a','b'+'c','d'+'e')", "abcde");
    ExpectString("StrCat4('a','b','c','d'+'e')", "abcde");
    ExpectString("StrCat4('a','b'+'c','d'+'e','f'+'g')", "abcdefg");
    ExpectString("GetStrSum3(10,'20',1+2)", "33");
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, PlaceHolderInAnyFunctionArg)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression("StrCat4('a',:$ph1,'c',:$ph2)"));
    expTree.SetStringValueOfPlaceHolder(1, "b");
    expTree.SetStringValueOfPlaceHolder(2, "d");
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_STREQ("abcd", expTree.GetResult()->strResult.c_str());

    ASSERT_TRUE(expTree.SetInfixExpression("StrCat3('a','b',:$ph1)"));
    expTree.SetStringValueOfPlaceHolder(1, "c");
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_STREQ("abc", expTree.GetResult()->strResult.c_str());
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, EvaluateAgain)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression("'a'+'b'"));
    for (int i = 0; i < 3; i++)
    {
        EXPECT_TRUE(expTree.EvaluateExpression());
        EXPECT_STREQ("ab", expTree.GetResult()->strResult.c_str());
    }

    ASSERT_TRUE(expTree.SetInfixExpression(":$ph1+:$ph2"));
    expTree.SetStringValueOfPlaceHolder(1, "A");
    expTree.SetStringValueOfPlaceHolder(2, "B");
    EXPECT_TRUE(expTree.EvaluateExpression());
    expTree.SetStringValueOfPlaceHolder(1, "C");
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_STREQ("CB", expTree.GetResult()->strResult.c_str());

    //result of previous evaluation should not remain
    ASSERT_TRUE(expTree.SetInfixExpression(":$ph1=1"));
    expTree.SetNumberLongValueOfPlaceHolder(1, 1);
    EXPECT_TRUE(expTree.EvaluateExpression());
    expTree.SetStringValueOfPlaceHolder(1, "x");
    EXPECT_FALSE(expTree.EvaluateExpression());
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, PlaceHolderAndStringLiteral)
{
    ExpressionTree expTree;
    const char* strExps[] = { ":$ph1='abc'", "'abc'=:$ph1", ":$ph1=StrCat('a','bc')" };
    for (const char* strExp : strExps)
    {
        SCOPED_TRACE(strExp);
        ASSERT_TRUE(expTree.SetInfixExpression(strExp));
        expTree.SetStringValueOfPlaceHolder(1, "abc");
        EXPECT_TRUE(expTree.EvaluateExpression());
        expTree.SetStringValueOfPlaceHolder(1, "'abc'"); //old style
        EXPECT_TRUE(expTree.EvaluateExpression());
        expTree.SetStringValueOfPlaceHolder(1, "abcd");
        EXPECT_FALSE(expTree.EvaluateExpression());
        expTree.SetStringValueOfPlaceHolder(1, "");
        EXPECT_FALSE(expTree.EvaluateExpression());
    }

    ASSERT_TRUE(expTree.SetInfixExpression(":$ph1+'x'"));
    expTree.SetStringValueOfPlaceHolder(1, "A");
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_STREQ("Ax", expTree.GetResult()->strResult.c_str());
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, PlaceHolderRange)
{
    ExpressionTree expTree;
    EXPECT_FALSE(expTree.SetNumberLongValueOfPlaceHolder(0, 1));
    EXPECT_FALSE(expTree.SetNumberFloatValueOfPlaceHolder(-1, 1.0f));
    EXPECT_FALSE(expTree.SetStringValueOfPlaceHolder(51, "a"));

    ASSERT_TRUE(expTree.SetInfixExpression(":$ph50=1"));
    EXPECT_FALSE(expTree.EvaluateExpression()); //value is not set
    EXPECT_TRUE(expTree.SetNumberLongValueOfPlaceHolder(50, 1));
    EXPECT_TRUE(expTree.EvaluateExpression());

    ExpectWrongExpression(":$ph0=1");
    ExpectWrongExpression(":$ph51=1");
    ExpectWrongExpression(":$ph99999999999999999999=1");
    ExpectWrongExpression(":$ph=1");
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, WrongExpression)
{
    const char* strExps[] = {
        "", "1 2", "12 3", "1+", "1 + * 2", "(1+2", "1+2)", "()", "(1+)", "1,2",
        "SumInt", "(SumInt)", "SumInt 1", "SumInt(1)", "SumInt(1,2,3)", "SumInt(1,)", "SumInt(,1)",
        "SumInt((1,2))", "SumInt(1,2", "GetInt100(1)", "GetInt100(())", "SumInt()",
        "1.2.3+1", ".+1", "'abc", "1=1 : junk", "1 ! 2"
    };
    for (const char* strExp : strExps)
    {
        ExpectWrongExpression(strExp);
    }
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, EvaluateWithoutValidExpression)
{
    ExpressionTree expTree;
    EXPECT_FALSE(expTree.EvaluateExpression());
    EXPECT_TRUE(expTree.GetResult() == NULL);
    EXPECT_EQ(0, expTree.GetDepth());

    ASSERT_TRUE(expTree.SetInfixExpression("1=1"));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_FALSE(expTree.SetInfixExpression("1+"));
    EXPECT_FALSE(expTree.EvaluateExpression());
    EXPECT_TRUE(expTree.GetResult() == NULL);

    ASSERT_TRUE(expTree.SetInfixExpression("1=1"));
    EXPECT_TRUE(expTree.EvaluateExpression());
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, InvalidDivision)
{
    ExpectEvaluationFail("1/0");
    ExpectEvaluationFail("1/(2-2)+1");
    ExpectEvaluationFail("SumInt(1/0, 1)");
    ExpectLong("6/-2", -3);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, LongString)
{
    string strA(5000, 'a');
    string strB(5000, 'b');
    string strAB = strA + strB;
    ExpectString(("'" + strA + "'+'" + strB + "'").c_str(), strAB.c_str());
    ExpectString(("StrCat('" + strA + "','" + strB + "')").c_str(), strAB.c_str());
    ExpectString(("StrCat3('" + strA + "','','" + strB + "')").c_str(), strAB.c_str());
    ExpectString(("StrCat4('" + strA + "','','','" + strB + "')").c_str(), strAB.c_str());
    ExpectString(("'" + strA + "'").c_str(), strA.c_str());
    ExpectLong(("StrLen('" + strA + "'+'" + strB + "')").c_str(), 10000);
    ExpectLong((string(2000, '0') + "1+1").c_str(), 2);

    ExpectBool((strA + "=" + strA).c_str(), true);
    ExpectBool(("'" + strA + "'='" + strA + "b'").c_str(), false);

    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression((":$ph1='" + strA + "'").c_str()));
    EXPECT_TRUE(expTree.SetStringValueOfPlaceHolder(1, strA.c_str()));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_TRUE(expTree.SetStringValueOfPlaceHolder(1, (strA + "a").c_str()));
    EXPECT_FALSE(expTree.EvaluateExpression());
    EXPECT_FALSE(expTree.SetStringValueOfPlaceHolder(1, NULL));
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, AndOrPriority)
{
    ExpectBool("1=1 | 1=1 & 1=0", true);
    ExpectBool("1=0 & 1=1 | 1=1", true);
    ExpectBool("(1=1 | 1=1) & 1=0", false);
    ExpectBool("1=1 || 1=1 && 1=0", true);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, FunctionArgsType)
{
    ExpectLong("SumInt(1.5,2)", 3);
    ExpectLong("SumInt3(1,2,1.5+1.5)", 6);
    ExpectEvaluationFail("SumInt('a',1)");
    ExpectEvaluationFail("StrLen(1)");

    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression("SumInt(:$ph1,2)"));
    expTree.SetNumberFloatValueOfPlaceHolder(1, 1.5f);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(3, expTree.GetResult()->nResultLong);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, Depth)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression("StrCat3('1','2',StrCat3('a','b',StrCat3('X','Y','Z')) )"));
    EXPECT_EQ(4, expTree.GetDepth());
    ASSERT_TRUE(expTree.SetInfixExpression("StrCat(':', '(' )"));
    EXPECT_EQ(2, expTree.GetDepth());
    ASSERT_TRUE(expTree.SetInfixExpression("'1' + StrCat3('A','B', StrCat3('C','D','E')) = '1ABCDE'"));
    EXPECT_EQ(5, expTree.GetDepth());
    ASSERT_TRUE(expTree.SetInfixExpression("GetInt100()"));
    EXPECT_EQ(1, expTree.GetDepth());
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, SingleOperand)
{
    ExpectLong("5", 5);
    ExpectLong("-5", -5);
    ExpectLong("((5))", 5);
    ExpectString("'abc'", "abc");
    ExpectString("''", "");
    ExpectString("abc", "abc");

    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression("1.5"));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_FLOAT_EQ(1.5f, expTree.GetResult()->nResultFloat);

    ASSERT_TRUE(expTree.SetInfixExpression(":$ph1"));
    EXPECT_FALSE(expTree.EvaluateExpression()); //value is not set
    expTree.SetNumberLongValueOfPlaceHolder(1, 0);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(0, expTree.GetResult()->nResultLong);
    expTree.SetStringValueOfPlaceHolder(1, "abc");
    for (int i = 0; i < 2; i++)
    {
        EXPECT_TRUE(expTree.EvaluateExpression());
        EXPECT_EQ(NODE_LITERAL, expTree.GetResult()->nResultType);
        EXPECT_STREQ("abc", expTree.GetResult()->strResult.c_str());
    }
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, CompareBool)
{
    ExpectBool("GetBool(1=1)=GetBool(1=1)", true);
    ExpectBool("GetBool(1=2)=GetBool(1=2)", true);
    ExpectBool("GetBool(1=1)=GetBool(1=2)", false);
    ExpectBool("GetBool(1=1)!=GetBool(1=2)", true);
    ExpectBool("GetBool(1=1)<>GetBool(1=1)", false);
    ExpectBool("(1=1)=(2=2)", true);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, NotCopyable)
{
    EXPECT_FALSE(std::is_copy_constructible<ExpressionTree>::value);
    EXPECT_FALSE(std::is_copy_assignable<ExpressionTree>::value);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, FloatFunctionArgs)
{
    const char* strExps[] = { "SumFloat(1.5,2)", "SumFloat(2,1.5)", "SumFloat(SumFloat(0.5,1),SumInt(1,1))" };
    ExpressionTree expTree;
    for (const char* strExp : strExps)
    {
        SCOPED_TRACE(strExp);
        ASSERT_TRUE(expTree.SetInfixExpression(strExp));
        EXPECT_TRUE(expTree.EvaluateExpression());
        EXPECT_EQ(NUMBER_FLOAT, expTree.GetResult()->nResultDetailedType);
        EXPECT_FLOAT_EQ(3.5f, expTree.GetResult()->nResultFloat);
    }

    ASSERT_TRUE(expTree.SetInfixExpression("SumFloat(:$ph1,:$ph2)"));
    expTree.SetNumberLongValueOfPlaceHolder(1, 1);
    expTree.SetNumberFloatValueOfPlaceHolder(2, 0.5f);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_FLOAT_EQ(1.5f, expTree.GetResult()->nResultFloat);

    ExpectLong("SumInt(1.5,2)", 3);
    ExpectEvaluationFail("SumFloat('a',1)");
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, UnsupportedOperation)
{
    const char* strExps[] = {
        "'a'-'b'", "'a'*'b'", "'a'/'b'", "'a' & 'b'", "'a' | 'b'",
        "1 & 1", "1 | 0", "1.5 & 1",
        "(1=1)+(1=1)", "(1=1)-(1=1)", "(1=1)*(1=1)", "(1=1)/(1=1)",
        "(1=1)<(1=2)", "(1=1)<=(1=2)", "(1=1)>(1=2)", "(1=1)>=(1=2)",
        "('a'-'b')=''", "StrLen('a'-'b')"
    };
    for (const char* strExp : strExps)
    {
        ExpectEvaluationFail(strExp);
    }

    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(":$ph1-:$ph2"));
    expTree.SetStringValueOfPlaceHolder(1, "a");
    expTree.SetStringValueOfPlaceHolder(2, "b");
    EXPECT_FALSE(expTree.EvaluateExpression());
    expTree.SetNumberLongValueOfPlaceHolder(1, 3);
    expTree.SetNumberLongValueOfPlaceHolder(2, 1);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(2, expTree.GetResult()->nResultLong);
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, FloatDivisionByZero)
{
    ExpectEvaluationFail("1.0/0");
    ExpectEvaluationFail("1/0.0");
    ExpectEvaluationFail("1.5/0.0");
    ExpectEvaluationFail("1.0/(0.5-0.5)=1");
}

///////////////////////////////////////////////////////////////////////////////
TEST(RegressionTest, NumberOutOfRange)
{
    ExpectWrongExpression("99999999999999999999");
    ExpectWrongExpression("-99999999999999999999");
    ExpectWrongExpression("1+99999999999999999999");
    ExpectWrongExpression((string(50, '9') + ".0").c_str());
    ExpectWrongExpression(("-" + string(50, '9') + ".0").c_str());

    ExpectLong(to_string(LONG_MAX).c_str(), LONG_MAX);
    ExpectLong(to_string(LONG_MIN).c_str(), LONG_MIN);
    ExpectEvaluationFail((to_string(LONG_MIN) + "/-1").c_str());
}
