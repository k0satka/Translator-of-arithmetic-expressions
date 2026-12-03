#include <gtest/gtest.h>
#include "Translator.hpp"
#include <numbers>
#include <limits>

struct ExpressionCase {
    std::string expression;
    double expected;
};

class PipelineTests : public ::testing::TestWithParam<ExpressionCase> {};

TEST_P(PipelineTests, CorrectResult) { //дописать с новым транслятором
    const ExpressionCase& testCase = GetParam();

    Translator translator;
    EXPECT_DOUBLE_EQ(translator.translate(testCase.expression), testCase.expected);
}

INSTANTIATE_TEST_SUITE_P(
    ArithmeticExpressions,
    PipelineTests,
    ::testing::Values(
        ExpressionCase{"42", 42.0},
        ExpressionCase{"2+3", 5.0},
        ExpressionCase{"2+3*4", 14.0},
        ExpressionCase{"(2+3)*4", 20.0},
        ExpressionCase{"10-3-2", 5.0},
        ExpressionCase{"24/4/2", 3.0},
        ExpressionCase{"2*(3+(4*5))", 46.0},
        ExpressionCase{"(2+3)*(4-1)", 15.0},
        ExpressionCase{"1.5+2.25", 3.75},
        ExpressionCase{".5*4", 2.0},
        ExpressionCase{"12.+3", 15.0},
        ExpressionCase{"5/2", 2.5},
        ExpressionCase{"2-4", -2.0},
        ExpressionCase{"2 + ( 3 * 4 )", 14.0},
        ExpressionCase{"0.1+0.2", 0.3},
        ExpressionCase{"2^3", 8.0},
        ExpressionCase{"2^3^2", 512.0},
        ExpressionCase{"(2^3)^2", 64.0},
        ExpressionCase{"2*3^2", 18.0},
        ExpressionCase{"2^3*2", 16.0},
        ExpressionCase{"4^0.5", 2.0},
        ExpressionCase{"5^0", 1.0},
        ExpressionCase{"2^1+3", 5.0},
        ExpressionCase{"-5", -5.0},
        ExpressionCase{"+4", 4.0},
        ExpressionCase{"--4", 4.0},
        ExpressionCase{"-+42", -42.0},
        ExpressionCase{"4+-2", 2.0},
        ExpressionCase{"4--2", 6.0},
        ExpressionCase{"2*-4", -8.0},
        ExpressionCase{"-(4+2)", -6.0},
        ExpressionCase{"-2^2", -4.0},
        ExpressionCase{"(-2)^2", 4.0},
        ExpressionCase{"2^-3", 0.125},
        ExpressionCase{"2^-3^2", 0.001953125},
        ExpressionCase{"4*-(-2)", 8},
        ExpressionCase{"sin(0)", 0},
        ExpressionCase{"cos(0)", 1},
        ExpressionCase{"sqrt(16)", 4},
        ExpressionCase{"exp(0)", 1},
        ExpressionCase{"log(E)", 1},
        ExpressionCase{"sin(PI/2)", 1}
    )
);

class InvalidExpressionTest : public testing::TestWithParam<std::string> {};

TEST_P(InvalidExpressionTest, ThrowsException) {
    Translator translator;
    EXPECT_THROW(translator.translate(GetParam()), std::runtime_error);
}

INSTANTIATE_TEST_SUITE_P(
    LexicalErrors,
    InvalidExpressionTest,
    testing::Values(
        "2@3",
        "."
    )
);

INSTANTIATE_TEST_SUITE_P(
    SyntaxErrors,
    InvalidExpressionTest,
    testing::Values(
        "1+*2",
        "(1+2",
        "1+2)",
        "1 2",
        "12.3.4",
        "2(3+4)",
        "()",
        ""
    )
);

INSTANTIATE_TEST_SUITE_P(
    EvaluationErrors,
    InvalidExpressionTest,
    testing::Values(
        "5/0",
        "5/(3-3)"
    )
);

//assign tests
TEST(AssignTest, Assign1) {
    Translator translator;

    translator.translate("x=5");
    EXPECT_DOUBLE_EQ(translator.translate("x"), 5.0);
}

TEST(AssignTest, Assign2) {
    Translator translator;

    translator.translate("x=5");
    EXPECT_DOUBLE_EQ(translator.translate("x+3"), 8.0);
}

TEST(AssignTest, Assign3) {
    Translator translator;

    translator.translate("x=42");
    translator.translate("x=x+1");
    EXPECT_DOUBLE_EQ(translator.translate("x"), 43.0);
}

TEST(AssignTest, Assign4) {
    Translator translator;

    translator.translate("x=y=42");
    EXPECT_DOUBLE_EQ(translator.translate("x+y"), 84.0);
}

TEST(AssignTest, Assign5) {
    Translator translator;

    translator.translate("x=-2");
    EXPECT_DOUBLE_EQ(translator.translate("x^2"), 4.0);
}

TEST(AssignTest, Assign6) {
    Translator translator;

    translator.translate("xyz_=42");
    EXPECT_DOUBLE_EQ(translator.translate("xyz_*2"), 84.0);
}

TEST(AssignTest, Assign7) {
    Translator translator;

    EXPECT_THROW(translator.translate("xyz_+42"), EvaluatorError);
}

TEST(AssignTest, Assign8) {
    Translator translator;

    EXPECT_THROW(translator.translate("3+42 = 1"), EvaluatorError);
}

TEST(AssignTest, Assign9) {
    Translator translator;

    translator.translate("x=42");
    EXPECT_THROW(translator.translate("x = 1/0"), EvaluatorError);
    EXPECT_DOUBLE_EQ(translator.translate("x"), 42.0);
}

TEST(ConstantsTest, Const1) {
    Translator translator;

    EXPECT_NEAR(translator.translate("PI"), std::numbers::pi, 1e-12);
}

TEST(ConstantsTest, Const2) {
    Translator translator;

    EXPECT_NEAR(translator.translate("2*PI"), 2*std::numbers::pi, 1e-12);
}

TEST(ConstantsTest, Const3) {
    Translator translator;

    EXPECT_NEAR(translator.translate("E^2"), std::numbers::e * std::numbers::e, 1e-12);
}

TEST(ConstantsTest, Const4) {
    Translator translator;

    translator.translate("r=2");
    EXPECT_NEAR(translator.translate("PI*r^2"), 4*std::numbers::pi, 1e-12);
}

TEST(ConstantsTest, Const5) {
    Translator translator;

    EXPECT_THROW(translator.translate("E=1"), EvaluatorError);
}

TEST(FunctionTest, FuncErrorTest2) {
    Translator translator;

    EXPECT_THROW(translator.translate("abcd(1)"), EvaluatorError);
}

TEST(FunctionTest, FixedArgumentCount) {
    Translator translator;

    EXPECT_NEAR(translator.translate("atan2(1,0)"), std::numbers::pi / 2, 1e-12);
    EXPECT_THROW(translator.translate("10+atan2(1)"), EvaluatorError);
    EXPECT_THROW(translator.translate("atan2(1,2,3)"), EvaluatorError);
    EXPECT_THROW(translator.translate("sin(1,2)"), EvaluatorError);
}

TEST(FunctionTest, VariableArgumentCount) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.translate("max(7)"), 7);
    EXPECT_DOUBLE_EQ(translator.translate("max(1+2,-4,max(3,(2+3)),.5)"), 5);
    EXPECT_DOUBLE_EQ(translator.translate("max(1,-2)"), 1);
}

TEST(FunctionTest, InvalidArgumentList) {
    Translator translator;

    for (const char* expression : {"1,2", "max((1,2))", "max(,1)", "max(1,)", "max(1,,2)", "max()", "max(+)"}) {
        EXPECT_THROW(translator.translate(expression), SyntaxError) << expression;
    }
}
