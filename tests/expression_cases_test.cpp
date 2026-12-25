#include <gtest/gtest.h>
#include "expression_tree.h"

//table driven test cases. one row is one test case.

///////////////////////////////////////////////////////////////////////////////
template <typename T>
struct ExpCase
{
    const char* strExp;
    T expected;
};

template <typename T>
ostream& operator<<(ostream& os, const ExpCase<T>& expCase)
{
    return os << expCase.strExp;
}

///////////////////////////////////////////////////////////////////////////////
class LongResult : public ::testing::TestWithParam< ExpCase<long> > {};

TEST_P(LongResult, Evaluate)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(GetParam().strExp));
    ASSERT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(NODE_NUMBER, expTree.GetResult()->nResultType);
    EXPECT_EQ(NUMBER_LONG, expTree.GetResult()->nResultDetailedType);
    EXPECT_EQ(GetParam().expected, expTree.GetResult()->nResultLong);
}

const ExpCase<long> longCases[] =
{
    //associativity, priority
    { "2-3-4", -5 },
    { "100/10/5", 2 },
    { "100/10*5", 50 },
    { "2*3+4*5", 26 },
    { "2+3*4-5", 9 },
    { "2*(3+4)*5", 70 },
    { "10-(2-3)", 11 },
    { "100/(10/5)", 50 },
    { "(((1+2)*3)-4)*5", 25 },
    //integer division
    { "10/4", 2 },
    { "-7/2", -3 },
    { "0/5", 0 },
    //sign
    { "+5", 5 },
    { "-0", 0 },
    { "1--1", 2 },
    { "1++1", 2 },
    { "1-+1", 0 },
    { "(-5)*-2", 10 },
    { "2*-3*-4", 24 },
    { "SumInt(-1,-2)", -3 },
    { "SumInt(1-2, - 3)", -4 },
    //number format, space, terminator
    { "007", 7 },
    { "2147483647", 2147483647L },
    { "  1  +  2  ", 3 },
    { "1+1;junk (", 2 },
    //functions
    { "SumInt ( 1 , 2 )", 3 },
    { "GetInt100( )", 100 },
    { "GetInt100()*GetInt100()-1", 9999 },
    { "SumInt(GetInt100(),GetInt100())", 200 },
    { "SumInt3(SumInt(1,2),SumInt(3,4),SumInt(5,6))", 21 },
    { "SumInt4(1*2,3*4,5*6,7*8)", 100 },
    { "SumInt4(GetInt100(),2,GetInt100(),4)", 206 },
    { "SumInt(1.9,-1.9)", 0 },
    { "SumInt(SumFloat(1.5,2),1)", 4 },
    { "StrLen('')", 0 },
    { "StrLen('  a  ')", 5 },
    { "StrLen('(a,b)+1')", 7 },
    { "StrLen('\xED\x95\x9C\xEA\xB8\x80')", 6 }, //utf-8, 2 korean characters
    { "StrLen(abc)", 3 },
    { "StrLen(StrCat3('a','bc','def'))*2", 12 },
    { "AsciiToInt('-5')", -5 },
    { "AsciiToInt('abc')", 0 },
    { "AsciiToInt(GetStrPlus100(1))+1", 102 },
};
INSTANTIATE_TEST_SUITE_P(Cases, LongResult, ::testing::ValuesIn(longCases));

///////////////////////////////////////////////////////////////////////////////
class FloatResult : public ::testing::TestWithParam< ExpCase<float> > {};

TEST_P(FloatResult, Evaluate)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(GetParam().strExp));
    ASSERT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(NODE_NUMBER, expTree.GetResult()->nResultType);
    EXPECT_EQ(NUMBER_FLOAT, expTree.GetResult()->nResultDetailedType);
    EXPECT_FLOAT_EQ(GetParam().expected, expTree.GetResult()->nResultFloat);
}

const ExpCase<float> floatCases[] =
{
    { "0.1+0.2", 0.3f },
    { "10/4.0", 2.5f },
    { "10.0/4", 2.5f },
    { "1.5*2", 3.0f },
    { "2*1.5", 3.0f },
    { "1.5*1.5", 2.25f },
    { "0.5-1", -0.5f },
    { "-1.5+1", -0.5f },
    { "1 - -0.5", 1.5f },
    { ".5+.5", 1.0f },
    { "5.", 5.0f },
    { "(1+2)*0.5", 1.5f },
    { "1/2+0.5", 0.5f }, //1/2 is integer division
    { "SumInt(1,2)*0.5", 1.5f },
    { "SumFloat(1.5,2)", 3.5f },
    { "SumFloat(1,2)", 3.0f },
    { "SumFloat(-1.5,1.25)", -0.25f },
    { "SumFloat(SumFloat(0.5,0.25),1+1)*2", 5.5f },
};
INSTANTIATE_TEST_SUITE_P(Cases, FloatResult, ::testing::ValuesIn(floatCases));

///////////////////////////////////////////////////////////////////////////////
class StringResult : public ::testing::TestWithParam< ExpCase<const char*> > {};

TEST_P(StringResult, Evaluate)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(GetParam().strExp));
    ASSERT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(NODE_LITERAL, expTree.GetResult()->nResultType);
    EXPECT_STREQ(GetParam().expected, expTree.GetResult()->strResult.c_str());
}

const ExpCase<const char*> stringCases[] =
{
    { "'a'+'b'+'c'", "abc" },
    { "'a'+('b'+'c')", "abc" },
    { "''+''", "" },
    { "'a'+''", "a" },
    { "' a '+' b '", " a  b " },
    { "a+b", "ab" },
    { "'1+2'+'=3'", "1+2=3" },
    { "'(' + ',' + ')'", "(,)" },
    { "':$ph1'+'x'", ":$ph1x" }, //not a placeholder
    { "'SumInt(1,2)'+';'", "SumInt(1,2);" },
    { "StrCat('','')", "" },
    { "StrCat('a'+'b','c')+'d'", "abcd" },
    { "StrCat3(StrCat('a','b'),StrCat('c','d'),StrCat('e','f'))", "abcdef" },
    { "StrCat4('a','b',StrCat('c','d'),StrCat('e','f'))", "abcdef" },
    { "GetStrPlus100(-100)", "0" },
    { "GetStrSum(-5,'5')", "0" },
    { "GetStrSumAndPlus100(1+1,2*2)", "106" },
    { "GetStrSum3(1,GetStrSum(1,'1'),SumInt(3,4))", "10" },
};
INSTANTIATE_TEST_SUITE_P(Cases, StringResult, ::testing::ValuesIn(stringCases));

///////////////////////////////////////////////////////////////////////////////
class BoolResult : public ::testing::TestWithParam< ExpCase<bool> > {};

TEST_P(BoolResult, Evaluate)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(GetParam().strExp));
    EXPECT_EQ(GetParam().expected, expTree.EvaluateExpression());
    EXPECT_EQ(NODE_BOOL, expTree.GetResult()->nResultType);
    EXPECT_EQ(GetParam().expected, expTree.GetResult()->bResult);
}

const ExpCase<bool> boolCases[] =
{
    //number : less, equal, greater
    { "1<2", true },
    { "2<2", false },
    { "2<=2", true },
    { "3<=2", false },
    { "2>2", false },
    { "2>=2", true },
    { "1>=2", false },
    { "2!=2", false },
    { "1<>2", true },
    { "-2<-1", true },
    //long and float
    { "1<1.5", true },
    { "1.5<1", false },
    { "2.0>=2", true },
    { "2<=2.0", true },
    { "1.5!=1", true },
    { "1.5=1.5", true },
    { "1.5>1.4", true },
    { "SumFloat(1.5,2)=3.5", true },
    //string
    { "'a'<'b'", true },
    { "'b'<'a'", false },
    { "'abc'<'abcd'", true },
    { "'a'>'B'", true },
    { "'a'>='a'", true },
    { "'a'<='a'", true },
    { "'a'<>'b'", true },
    { "'a'!='a'", false },
    { "'a'='A'", false },
    { "''=''", true },
    { "'a '='a'", false },
    { "'10'<'9'", true }, //compared as string
    { "SumIntX='SumIntX'", true },
    //logic
    { "1+2*3=7 & 10/2>=5", true },
    { "1=1 & 1=1 & 1=2", false },
    { "1=2 | 1=2 | 1=1", true },
    { "(1=1 | 1=2) & (2=3 | 2=2)", true },
    { "1=2 & 1=1 | 1=2 & 1=1", false },
    { "1=2 & (1=1 | 1=1)", false },
    { "1<2=(2<3)", true },
    //functions
    { "GetBool(1=1 & 'a'='a')", true },
    { "GetBool(1=2 | 'a'='b')", false },
    { "GetBool(1=1) & GetBool(1=2)", false },
    { "GetBool(1=1) | GetBool(1=2)", true },
    { "testBool(1,'a',1=2)", false },
    { "testBool(1+1,'a'+'b',GetBool(2>1))", true },
    { "testBool2(1,GetBool(1=1))=testBool2(2,3>2)", true },
};
INSTANTIATE_TEST_SUITE_P(Cases, BoolResult, ::testing::ValuesIn(boolCases));

///////////////////////////////////////////////////////////////////////////////
//valid expression, but it can not be evaluated
class EvaluationFail : public ::testing::TestWithParam<const char*> {};

TEST_P(EvaluationFail, Evaluate)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(GetParam()));
    EXPECT_FALSE(expTree.EvaluateExpression());
    EXPECT_EQ(NODE_UNKNOWN, expTree.GetResult()->nResultType);
}

const char* const evaluationFailCases[] =
{
    "1+'a'",
    "'a'+1",
    "1='1'",
    "(1=1)=1",
    "(1=1) & 1",
    "'a' | (1=1)",
    "1+1/0",
    "(1/0)=1",
    "1=1 | 1/0=1",
    "StrCat(1,'a')",
    "StrCat('a',1=1)",
    "StrCat3('a','b',3)",
    "SumInt4(1,2,3,'4')",
    "SumFloat('a',1)",
    "GetBool(1)",
    "testBool('a','a',1=1)",
    "StrLen(StrCat('a',1))",
};
INSTANTIATE_TEST_SUITE_P(Cases, EvaluationFail, ::testing::ValuesIn(evaluationFailCases));

///////////////////////////////////////////////////////////////////////////////
class WrongExpression : public ::testing::TestWithParam<const char*> {};

TEST_P(WrongExpression, Set)
{
    ExpressionTree expTree;
    EXPECT_FALSE(expTree.SetInfixExpression(GetParam()));
    EXPECT_FALSE(expTree.EvaluateExpression());
    EXPECT_TRUE(expTree.GetResult() == NULL);
}

const char* const wrongCases[] =
{
    "   ", ";", "-", "*1", "1**2", "--1", "-(1+2)",
    "1==1", "1=>2", "!1", "1=1 &", "| 1=1", "1=1 &&& 1=1",
    "(", ")", ")1(", "((1)", "(1))", "1(2)", "(1)(2)",
    "a b", "'a''b'", "'", "1abc", "1..2",
    ",", "GetInt100", "SumInt(1,2)3", "SumInt(1,2)(3)", "SumInt(1 2)", "SumInt(1,,2)",
    "StrCat('a')", "StrCat('a,'b')", "StrCat3('a','b')",
    "1%2", "@", ":ph1", ":$ph1:$ph2", ":$ph1x", ":$ph-1",
};
INSTANTIATE_TEST_SUITE_P(Cases, WrongExpression, ::testing::ValuesIn(wrongCases));

///////////////////////////////////////////////////////////////////////////////
TEST(PlaceHolderCases, AllPlaceHolders)
{
    string strExp = ":$ph1";
    for (int i = 2; i <= MAX_PLACE_HOLDER; i++)
    {
        strExp += "+:$ph" + to_string(i);
    }
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(strExp.c_str()));
    for (int i = 1; i <= MAX_PLACE_HOLDER; i++)
    {
        EXPECT_TRUE(expTree.SetNumberLongValueOfPlaceHolder(i, i));
    }
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(1275, expTree.GetResult()->nResultLong);
}

TEST(PlaceHolderCases, SamePlaceHolderTwice)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(":$ph1*:$ph1-:$ph01"));
    expTree.SetNumberLongValueOfPlaceHolder(1, -3);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(12, expTree.GetResult()->nResultLong);
}

TEST(PlaceHolderCases, ChangeType)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(":$ph1+:$ph2"));
    expTree.SetNumberLongValueOfPlaceHolder(1, 1);
    expTree.SetNumberFloatValueOfPlaceHolder(2, 0.5f);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_FLOAT_EQ(1.5f, expTree.GetResult()->nResultFloat);

    expTree.SetStringValueOfPlaceHolder(2, "a");
    EXPECT_FALSE(expTree.EvaluateExpression());

    expTree.SetStringValueOfPlaceHolder(1, "b");
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_STREQ("ba", expTree.GetResult()->strResult.c_str());

    expTree.SetNumberLongValueOfPlaceHolder(1, 1);
    expTree.SetNumberLongValueOfPlaceHolder(2, 2);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(NUMBER_LONG, expTree.GetResult()->nResultDetailedType);
    EXPECT_EQ(3, expTree.GetResult()->nResultLong);
}

TEST(PlaceHolderCases, ValueRemainsAfterNewExpression)
{
    ExpressionTree expTree;
    expTree.SetNumberLongValueOfPlaceHolder(1, 10);
    ASSERT_TRUE(expTree.SetInfixExpression(":$ph1*2"));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(20, expTree.GetResult()->nResultLong);
    ASSERT_TRUE(expTree.SetInfixExpression("100/:$ph1"));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(10, expTree.GetResult()->nResultLong);
}

TEST(PlaceHolderCases, CompareTwoStrings)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(":$ph1=:$ph2"));
    expTree.SetStringValueOfPlaceHolder(1, "it's");
    expTree.SetStringValueOfPlaceHolder(2, "it's");
    EXPECT_TRUE(expTree.EvaluateExpression());
    expTree.SetStringValueOfPlaceHolder(2, "its");
    EXPECT_FALSE(expTree.EvaluateExpression());
    expTree.SetStringValueOfPlaceHolder(1, "");
    expTree.SetStringValueOfPlaceHolder(2, "");
    EXPECT_TRUE(expTree.EvaluateExpression());
}

TEST(PlaceHolderCases, RecoverAfterDivisionByZero)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression("10/:$ph1=5"));
    expTree.SetNumberLongValueOfPlaceHolder(1, 0);
    EXPECT_FALSE(expTree.EvaluateExpression());
    EXPECT_EQ(NODE_UNKNOWN, expTree.GetResult()->nResultType);
    expTree.SetNumberLongValueOfPlaceHolder(1, 2);
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(NODE_BOOL, expTree.GetResult()->nResultType);
}

TEST(PlaceHolderCases, FunctionArgs)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression("testBool(:$ph1,:$ph2,:$ph1>5) & SumFloat(:$ph1,:$ph3)=10.5"));
    expTree.SetNumberLongValueOfPlaceHolder(1, 10);
    expTree.SetStringValueOfPlaceHolder(2, "a");
    expTree.SetNumberFloatValueOfPlaceHolder(3, 0.5f);
    EXPECT_TRUE(expTree.EvaluateExpression());
    expTree.SetNumberLongValueOfPlaceHolder(1, 5);
    EXPECT_FALSE(expTree.EvaluateExpression());
}

///////////////////////////////////////////////////////////////////////////////
TEST(StateCases, TreesAreIndependent)
{
    ExpressionTree expTree1;
    ExpressionTree expTree2;
    ASSERT_TRUE(expTree1.SetInfixExpression("StrCat(:$ph1,'x')"));
    ASSERT_TRUE(expTree2.SetInfixExpression("StrCat(:$ph1,'y')"));
    expTree1.SetStringValueOfPlaceHolder(1, "a");
    expTree2.SetStringValueOfPlaceHolder(1, "b");
    EXPECT_TRUE(expTree1.EvaluateExpression());
    EXPECT_TRUE(expTree2.EvaluateExpression());
    EXPECT_STREQ("ax", expTree1.GetResult()->strResult.c_str());
    EXPECT_STREQ("by", expTree2.GetResult()->strResult.c_str());
}

TEST(StateCases, EvaluateManyTimes)
{
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression("StrLen(StrCat3('a'+'b',:$ph1,'c'+'d'))+:$ph2"));
    expTree.SetStringValueOfPlaceHolder(1, "x");
    for (int i = 0; i < 1000; i++)
    {
        expTree.SetNumberLongValueOfPlaceHolder(2, i);
        ASSERT_TRUE(expTree.EvaluateExpression());
        ASSERT_EQ(5 + i, expTree.GetResult()->nResultLong);
    }
}

///////////////////////////////////////////////////////////////////////////////
TEST(LargeExpression, ManyTerms)
{
    string strExp = "1";
    for (int i = 1; i < 2000; i++)
    {
        strExp += "+1";
    }
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(strExp.c_str()));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(2000, expTree.GetResult()->nResultLong);
    EXPECT_EQ(2000, expTree.GetDepth());
}

TEST(LargeExpression, NestedParenthesis)
{
    string strExp = string(500, '(') + "1+2" + string(500, ')') + "*3";
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(strExp.c_str()));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(9, expTree.GetResult()->nResultLong);
}

TEST(LargeExpression, NestedFunctions)
{
    //nested in the 3rd argument
    string strExp = "'x'";
    for (int i = 0; i < 200; i++)
    {
        strExp = "StrCat3('a','b'," + strExp + ")";
    }
    ExpressionTree expTree;
    ASSERT_TRUE(expTree.SetInfixExpression(strExp.c_str()));
    EXPECT_TRUE(expTree.EvaluateExpression());
    EXPECT_EQ(401u, expTree.GetResult()->strResult.length());
    EXPECT_EQ(201, expTree.GetDepth());
}
