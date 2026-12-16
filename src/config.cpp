#include "sis/config.hpp"

#include <cstdlib>

#include "sis/errors.hpp"

namespace sis {
namespace {

std::string envOr(const std::string& key, const std::string& fallback) {
    const char* v = std::getenv(key.c_str());
    return (v != nullptr && *v != '\0') ? std::string(v) : fallback;
}

// Quotes a value for a libpq connection string: wrap in single quotes and
// escape backslashes and single quotes, so passwords with spaces or quotes work.
std::string quote(const std::string& value) {
    std::string out = "'";
    for (char c : value) {
        if (c == '\\' || c == '\'') out += '\\';
        out += c;
    }
    out += "'";
    return out;
}

}  // namespace

DbConfig DbConfig::fromEnv(const std::string& prefix) {
    DbConfig c;
    c.host = envOr(prefix + "HOST", c.host);
    c.port = envOr(prefix + "PORT", c.port);
    c.dbname = envOr(prefix + "NAME", c.dbname);
    c.user = envOr(prefix + "USER", c.user);
    c.password = envOr(prefix + "PASSWORD", "");
    c.schema = envOr(prefix + "SCHEMA", "");
    if (c.password.empty()) {
        throw DatabaseError(prefix + "PASSWORD is not set. Start the system with ./scripts/start.sh.");
    }
    return c;
}

std::string DbConfig::connectionString() const {
    std::string s = "host=" + quote(host) + " port=" + quote(port) + " dbname=" + quote(dbname) +
                    " user=" + quote(user) + " password=" + quote(password) +
                    " connect_timeout=" + std::to_string(connectTimeoutSeconds) +
                    " application_name='sis-cli'";
    if (!schema.empty()) s += " options=" + quote("-c search_path=" + schema);
    return s;
}

std::string DbConfig::describe() const {
    return user + "@" + host + ":" + port + "/" + dbname + (schema.empty() ? "" : " (schema " + schema + ")");
}

}  // namespace sis
