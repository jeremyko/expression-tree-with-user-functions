# c++ expression tree library

http://jeremyko.blogspot.kr/2014/03/c-expression-tree.html

# Usage 

## compile
cmake 3.14 or later is required. The library is built with c++11.
```
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

## test
googletest is used. If it is not installed, cmake downloads it. Tests are built with c++17.
```
ctest -C Release --output-on-failure
```

## operator priority
From highest to lowest. Operators on the same line are evaluated from left to right.

1. `*` `/`
2. `+` `-`
3. `=` `!=` `<>` `>` `>=` `<` `<=`
4. `&` `&&`
5. `|` `||`

## return values and errors
- `SetInfixExpression()` returns `false` if the expression is wrong. In this case `EvaluateExpression()` returns `false` and `GetResult()` returns `NULL`.
- `EvaluateExpression()` returns the result of a comparison or a bool function. For other expressions, it returns whether the evaluation succeeded.
- Division by zero, type mismatch and unsupported operations such as `'a'-'b'` or `1 & 1` also return `false`. To distinguish them from a false comparison, check `GetResult()->nResultType`. It is `NODE_BOOL` only if the comparison was evaluated.
- A number that does not fit in `long` or `float` is a wrong expression. The range of `long` depends on the platform. (32 bit on Windows)

## general arithmetic
```cpp
ExpressionTree expTree;
expression_result* pExpressionRslt;
bool bRslt = false;

bRslt = expTree.SetInfixExpression("1 * -2 ");
EXPECT_TRUE(bRslt);
if (bRslt)
{
   bRslt = expTree.EvaluateExpression();
   EXPECT_TRUE(bRslt);
   pExpressionRslt = expTree.GetResult();
   cout << "expTree.EvaluateExpression returns :" 
        << pExpressionRslt->nResultLong << "\n";
   EXPECT_EQ(-2, pExpressionRslt->nResultLong);
}
```
## custom user functions
```cpp
//see user_functions.h, user_functions.cpp
//-----------------------------------------------------
bRslt = expTree.SetInfixExpression("SumInt4(SumInt4(1,1+1,1+1,2), 1+1, 1+1, 1+1)");
EXPECT_TRUE(bRslt);
bRslt = expTree.EvaluateExpression();
EXPECT_TRUE(bRslt);
pExpressionRslt = expTree.GetResult();
cout << "expTree.EvaluateExpression returns :" 
     << pExpressionRslt->nResultLong << "\n";
EXPECT_EQ(13, pExpressionRslt->nResultLong);
   
//-----------------------------------------------------
bRslt = expTree.SetInfixExpression("GetBool('1'='1')");
EXPECT_TRUE(bRslt);
bRslt = expTree.EvaluateExpression();
EXPECT_TRUE(bRslt);
   
//-----------------------------------------------------
bRslt = expTree.SetInfixExpression("StrCat('ab','cd')=StrCat('a','b')+StrCat('c','d') ");
EXPECT_TRUE(bRslt);
bRslt = expTree.EvaluateExpression();
EXPECT_TRUE(bRslt);
   
//-----------------------------------------------------
bRslt = expTree.SetInfixExpression("StrCat3('1','2',StrCat3('a','b',StrCat3('X','Y','Z')) )");
EXPECT_TRUE(bRslt);
bRslt = expTree.EvaluateExpression();
EXPECT_TRUE(bRslt);
EXPECT_EQ(4, expTree.GetDepth());
pExpressionRslt = expTree.GetResult();
cout << "expTree.EvaluateExpression returns :" << pExpressionRslt->strResult << "\n";
EXPECT_STREQ("12abXYZ", pExpressionRslt->strResult.c_str());
```

## register functions at runtime
```cpp
// register before SetInfixExpression. It is available only in this object.
expTree.RegisterFunction("Max", FUNC_RTN_DETAILED_LONG, { FUNC_ARG_NUM, FUNC_ARG_NUM },
    [](const vector<const expression_result*>& args, expression_result& rslt)
    {
        rslt.nResultLong = max(args[0]->nResultLong, args[1]->nResultLong);
        return true; // false : evaluation fails
    });

bRslt = expTree.SetInfixExpression("Max(:$ph1, 10) + 1");
```

| return type | set to |
|---|---|
| `FUNC_RTN_DETAILED_LONG` | `rslt.nResultLong` |
| `FUNC_RTN_DETAILED_FLOAT` | `rslt.nResultFloat` |
| `FUNC_RTN_DETAILED_STR` | `rslt.strResult` |
| `FUNC_RTN_DETAILED_BOOL` | `rslt.bResult` |

| argument type | read from |
|---|---|
| `FUNC_ARG_NUM` | `args[i]->nResultLong` |
| `FUNC_ARG_FLOAT` | `args[i]->nResultFloat` |
| `FUNC_ARG_STR` | `args[i]->strResult` |
| `FUNC_ARG_BOOL` | `args[i]->bResult` |

`RegisterFunction()` returns `false` if
- the name already exists. (including built-in functions)
- the name is longer than 49 characters, or has a character other than letters, digits and `_`, or starts with a digit.
- there are more than 30 arguments, or a type is invalid, or the function is empty.

## using placeholder
- The number of a placeholder is from 1 to 50.
- Evaluation fails if the value of a placeholder is not set.
- Quotation marks are not needed for string values : `SetStringValueOfPlaceHolder ( 1, "abc" )` matches `:$ph1='abc'`.

```cpp
// placeholder identifier is :$ph1, :$ph2, .... :$ph50 (max)
bRslt = expTree.SetInfixExpression ( ":$ph1+:$ph2" );
EXPECT_TRUE ( bRslt );
if ( bRslt )
{
    expTree.SetNumberLongValueOfPlaceHolder ( 1, 1 );
    expTree.SetNumberLongValueOfPlaceHolder ( 2, 2 );
    bRslt = expTree.EvaluateExpression ( );
    EXPECT_TRUE ( bRslt );
    pExpressionRslt = expTree.GetResult ( );
    cout << "expTree.EvaluateExpression returns :" << pExpressionRslt->nResultLong << "\n";
    EXPECT_EQ ( 3, pExpressionRslt->nResultLong );
        
    //-----------------------------------------------------
    //there's no rebuild tree
    expTree.SetNumberFloatValueOfPlaceHolder ( 1, 2.0f );
    expTree.SetNumberFloatValueOfPlaceHolder ( 2, 3.0f );
    bRslt = expTree.EvaluateExpression ( );
    EXPECT_TRUE ( bRslt );
    pExpressionRslt = expTree.GetResult ( );
    cout << "expTree.EvaluateExpression returns :" << pExpressionRslt->nResultFloat << "\n";
    EXPECT_FLOAT_EQ ( 5.0f, pExpressionRslt->nResultFloat );

    //-----------------------------------------------------
    expTree.SetStringValueOfPlaceHolder ( 1, "A" );
    expTree.SetStringValueOfPlaceHolder ( 2, "B" );
    bRslt = expTree.EvaluateExpression ( );
    EXPECT_TRUE ( bRslt );
    pExpressionRslt = expTree.GetResult ( );
    cout << "expTree.EvaluateExpression returns :" << pExpressionRslt->strResult << "\n";
    EXPECT_STREQ ( "AB", pExpressionRslt->strResult.c_str() );
}
```

### type of number arguments
- `FUNC_ARG_NUM` : integer. The fractional part is discarded. `SumInt(1.5,2)` is 3.
- `FUNC_ARG_FLOAT` : float. An integer is converted to float. `SumFloat(1.5,2)` is 3.5. Use it with `FUNC_RTN_DETAILED_FLOAT` to return float.

`strResult` is `std::string`. Use `c_str()` if a C string is needed.

# Limitations
- `ExpressionTree` can not be copied. Pass it by reference or pointer.
