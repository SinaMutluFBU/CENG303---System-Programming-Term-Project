#include <gtest/gtest.h>

#include "sis/errors.hpp"
#include "sis/validator.hpp"

using namespace sis;
namespace v = sis::validator;

TEST(ValidatorId, AcceptsPositiveIntegers) {
    EXPECT_EQ(v::parseId("1001"), 1001);
    EXPECT_EQ(v::parseId(" 7 "), 7);
    EXPECT_EQ(v::parseId("2147483647"), 2147483647);
}

TEST(ValidatorId, RejectsZeroNegativeTextAndOverflow) {
    EXPECT_THROW(v::parseId("0"), ValidationError);
    EXPECT_THROW(v::parseId("-5"), ValidationError);
    EXPECT_THROW(v::parseId("12a"), ValidationError);
    EXPECT_THROW(v::parseId(""), ValidationError);
    EXPECT_THROW(v::parseId("2147483648"), ValidationError);
    EXPECT_THROW(v::parseId("99999999999999999999"), ValidationError);
}

TEST(ValidatorName, AcceptsTurkishLettersHyphenAndApostrophe) {
    EXPECT_EQ(v::name("Ali", "Name"), "Ali");
    EXPECT_EQ(v::name("  Şükrü Çağrı ", "Name"), "Şükrü Çağrı");
    EXPECT_EQ(v::name("O'Neil-Smith", "Surname"), "O'Neil-Smith");
}

TEST(ValidatorName, RejectsEmptyDigitsSymbolsAndTooLong) {
    EXPECT_THROW(v::name("   ", "Name"), ValidationError);
    EXPECT_THROW(v::name("Ali1", "Name"), ValidationError);
    EXPECT_THROW(v::name("Robert'); DROP TABLE students;--", "Name"), ValidationError);
    EXPECT_THROW(v::name(std::string(51, 'a'), "Name"), ValidationError);
    EXPECT_NO_THROW(v::name(std::string(50, 'a'), "Name"));
}

TEST(ValidatorDepartment, NormalisesToUpperCase) {
    EXPECT_EQ(v::department("cse"), "CSE");
    EXPECT_EQ(v::department(" Ee "), "EE");
}

TEST(ValidatorDepartment, RejectsInvalidCodes) {
    EXPECT_THROW(v::department("C"), ValidationError);
    EXPECT_THROW(v::department("CSE-1"), ValidationError);
    EXPECT_THROW(v::department("ABCDEFGHIJK"), ValidationError);
}

TEST(ValidatorEmail, AcceptsAndLowercasesValidAddresses) {
    EXPECT_EQ(v::email("Ali.Yilmaz@School.EDU"), "ali.yilmaz@school.edu");
    EXPECT_EQ(v::email("a+b@mail.co.uk"), "a+b@mail.co.uk");
}

TEST(ValidatorEmail, RejectsMalformedAddresses) {
    for (const char* bad : {"", "ali", "ali@", "@school.edu", "ali@school", "ali@@school.edu",
                            "ali..y@school.edu", "ali yilmaz@school.edu", "ali@school.e"}) {
        EXPECT_THROW(v::email(bad), ValidationError) << "accepted: " << bad;
    }
}

TEST(ValidatorUpdate, RequiresAtLeastOneField) {
    EXPECT_THROW(v::update(StudentUpdate{}), ValidationError);
    StudentUpdate u;
    u.email = "NEW@school.edu";
    const auto out = v::update(u);
    ASSERT_TRUE(out.email.has_value());
    EXPECT_EQ(*out.email, "new@school.edu");
    EXPECT_FALSE(out.name.has_value());
}
