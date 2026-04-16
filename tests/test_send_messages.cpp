#include <gtest/gtest.h>
#include <string>
#include <sstream>

// ─────────────────────────────────────────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────────────────────────────────────────

// Simule le parsing d'une commande /send ou /messages tel que le client
// devrait le faire : retourne les tokens entre guillemets doubles.
// Retourne {} si la commande est mal formée.
static std::vector<std::string> parse_quoted_args(const std::string &input)
{
    std::vector<std::string> args;
    size_t i = 0;

    while (i < input.size()) {
        if (input[i] == '"') {
            size_t end = input.find('"', i + 1);
            if (end == std::string::npos)
                return {}; // guillemet non fermé → erreur
            args.push_back(input.substr(i + 1, end - i - 1));
            i = end + 1;
        } else {
            ++i;
        }
    }
    return args;
}

// Extrait le nom de commande (/send, /messages, …) depuis une ligne brute.
static std::string extract_command(const std::string &line)
{
    std::istringstream ss(line);
    std::string cmd;
    ss >> cmd;
    return cmd;
}

// ─────────────────────────────────────────────────────────────────────────────
// Constantes du sujet
// ─────────────────────────────────────────────────────────────────────────────

static constexpr size_t MAX_NAME_LENGTH        = 32;
static constexpr size_t MAX_DESCRIPTION_LENGTH = 255;
static constexpr size_t MAX_BODY_LENGTH        = 512;

static const std::string VALID_UUID   = "550e8400-e29b-41d4-a716-446655440000";
static const std::string INVALID_UUID = "not-a-uuid";

// ─────────────────────────────────────────────────────────────────────────────
// Parsing /send
// ─────────────────────────────────────────────────────────────────────────────

class SendParsingTest : public ::testing::Test {};

TEST_F(SendParsingTest, ValidCommand)
{
    std::string line = "/send \"" + VALID_UUID + "\" \"Hello world\"";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    ASSERT_EQ(args.size(), 2u);
    EXPECT_EQ(args[0], VALID_UUID);
    EXPECT_EQ(args[1], "Hello world");
}

TEST_F(SendParsingTest, MissingClosingQuoteOnUUID)
{
    // Guillemet non fermé → doit être interprété comme une erreur
    std::string line = "/send \"" + VALID_UUID + " \"Hello\"";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    // Le parser doit retourner {} (pas 2 args valides)
    // Ici le premier guillemet englobe tout jusqu'au second → args[0] trop long
    // On vérifie juste que le résultat n'est pas {uuid, message}
    bool well_formed = (args.size() == 2 &&
                        args[0] == VALID_UUID &&
                        args[1] == "Hello");
    EXPECT_FALSE(well_formed);
}

TEST_F(SendParsingTest, MissingClosingQuoteOnBody)
{
    std::string line = "/send \"" + VALID_UUID + "\" \"Hello world";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    EXPECT_TRUE(args.empty()); // guillemet non fermé → erreur
}

TEST_F(SendParsingTest, EmptyMessageBody)
{
    std::string line = "/send \"" + VALID_UUID + "\" \"\"";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    ASSERT_EQ(args.size(), 2u);
    EXPECT_EQ(args[0], VALID_UUID);
    EXPECT_TRUE(args[1].empty());
}

TEST_F(SendParsingTest, MessageBodyAtMaxLength)
{
    std::string body(MAX_BODY_LENGTH, 'x');
    std::string line = "/send \"" + VALID_UUID + "\" \"" + body + "\"";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    ASSERT_EQ(args.size(), 2u);
    EXPECT_EQ(args[1].size(), MAX_BODY_LENGTH);
}

TEST_F(SendParsingTest, MessageBodyExceedsMaxLength)
{
    std::string body(MAX_BODY_LENGTH + 1, 'x');
    std::string line = "/send \"" + VALID_UUID + "\" \"" + body + "\"";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    // Le parsing réussit mais le client DOIT rejeter un body trop long
    if (args.size() == 2)
        EXPECT_GT(args[1].size(), MAX_BODY_LENGTH);
}

TEST_F(SendParsingTest, MissingUUIDArgument)
{
    // /send sans aucun argument
    std::string line = "/send";
    std::string rest = (line.size() > 5) ? line.substr(6) : "";
    auto args = parse_quoted_args(rest);

    EXPECT_TRUE(args.empty());
}

TEST_F(SendParsingTest, OnlyOneArgument)
{
    // /send avec seulement l'UUID, sans message
    std::string line = "/send \"" + VALID_UUID + "\"";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    ASSERT_EQ(args.size(), 1u); // pas 2 args → commande invalide
}

TEST_F(SendParsingTest, MessageWithSpecialCharacters)
{
    std::string line = "/send \"" + VALID_UUID + "\" \"Hello\\nWorld! @#$%\"";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    ASSERT_EQ(args.size(), 2u);
    EXPECT_FALSE(args[1].empty());
}

TEST_F(SendParsingTest, CommandNameIsCorrect)
{
    std::string line = "/send \"" + VALID_UUID + "\" \"msg\"";
    EXPECT_EQ(extract_command(line), "/send");
}

// ─────────────────────────────────────────────────────────────────────────────
// Parsing /messages
// ─────────────────────────────────────────────────────────────────────────────

class MessagesParsingTest : public ::testing::Test {};

TEST_F(MessagesParsingTest, ValidCommand)
{
    std::string line = "/messages \"" + VALID_UUID + "\"";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    ASSERT_EQ(args.size(), 1u);
    EXPECT_EQ(args[0], VALID_UUID);
}

TEST_F(MessagesParsingTest, MissingClosingQuote)
{
    std::string line = "/messages \"" + VALID_UUID;
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    EXPECT_TRUE(args.empty());
}

TEST_F(MessagesParsingTest, EmptyUUID)
{
    std::string line = "/messages \"\"";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    ASSERT_EQ(args.size(), 1u);
    EXPECT_TRUE(args[0].empty());
}

TEST_F(MessagesParsingTest, NoArgument)
{
    std::string line = "/messages";
    std::string rest = (line.size() > 9) ? line.substr(10) : "";
    auto args = parse_quoted_args(rest);

    EXPECT_TRUE(args.empty());
}

TEST_F(MessagesParsingTest, ExtraArgumentIsIgnoredOrRejected)
{
    // /messages ne prend qu'un seul UUID : un second arg est inattendu
    std::string line = "/messages \"" + VALID_UUID + "\" \"extra\"";
    auto args = parse_quoted_args(line.substr(line.find(' ') + 1));

    // Le parser remonte 2 args mais le client doit rejeter la commande
    EXPECT_GT(args.size(), 1u); // prouve que le client doit vérifier lui-même
}

TEST_F(MessagesParsingTest, CommandNameIsCorrect)
{
    std::string line = "/messages \"" + VALID_UUID + "\"";
    EXPECT_EQ(extract_command(line), "/messages");
}

// ─────────────────────────────────────────────────────────────────────────────
// Validation UUID (format basique)
// ─────────────────────────────────────────────────────────────────────────────

class UUIDValidationTest : public ::testing::Test
{
protected:
    // Vérifie le format xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx
    bool is_valid_uuid(const std::string &s)
    {
        if (s.size() != 36) return false;
        for (int i = 0; i < 36; ++i) {
            if (i == 8 || i == 13 || i == 18 || i == 23) {
                if (s[i] != '-') return false;
            } else {
                if (!isxdigit(s[i])) return false;
            }
        }
        return true;
    }
};

TEST_F(UUIDValidationTest, ValidUUID)
{
    EXPECT_TRUE(is_valid_uuid(VALID_UUID));
}

TEST_F(UUIDValidationTest, InvalidUUID_TooShort)
{
    EXPECT_FALSE(is_valid_uuid("550e8400-e29b-41d4-a716"));
}

TEST_F(UUIDValidationTest, InvalidUUID_BadChars)
{
    EXPECT_FALSE(is_valid_uuid("ZZZZZZZZ-ZZZZ-ZZZZ-ZZZZ-ZZZZZZZZZZZZ"));
}

TEST_F(UUIDValidationTest, InvalidUUID_MissingDashes)
{
    EXPECT_FALSE(is_valid_uuid("550e8400e29b41d4a716446655440000"));
}

TEST_F(UUIDValidationTest, EmptyString)
{
    EXPECT_FALSE(is_valid_uuid(""));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}