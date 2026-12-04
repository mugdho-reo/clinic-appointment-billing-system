#include "clinic/auth/AuthService.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "clinic/core/Config.hpp"

namespace clinic::auth {

namespace {

constexpr uint32_t kSha256K[64] = {
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U, 0x3956c25bU, 0x59f111f1U, 0x923f82a4U,
    0xab1c5ed5U, 0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U, 0x72be5d74U, 0x80deb1feU,
    0x9bdc06a7U, 0xc19bf174U, 0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU, 0x2de92c6fU,
    0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU, 0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
    0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U, 0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU,
    0x53380d13U, 0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U, 0xa2bfe8a1U, 0xa81a664bU,
    0xc24b8b70U, 0xc76c51a3U, 0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U, 0x19a4c116U,
    0x1e376c08U, 0x2748774cU, 0x34b0bcb5U, 0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
    0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U, 0x90befffaU, 0xa4506cebU, 0xbef9a3f7U,
    0xc67178f2U};

uint32_t rotr(uint32_t x, uint32_t n) {
  return (x >> n) | (x << (32 - n));
}

std::string sha256Hex(const std::string& input) {
  std::vector<uint8_t> msg(input.begin(), input.end());
  const uint64_t bit_len = static_cast<uint64_t>(msg.size()) * 8ULL;
  msg.push_back(0x80U);
  while ((msg.size() % 64) != 56) {
    msg.push_back(0x00U);
  }
  for (int i = 7; i >= 0; --i) {
    msg.push_back(static_cast<uint8_t>((bit_len >> (i * 8)) & 0xFFU));
  }

  std::array<uint32_t, 8> h = {0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
                               0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U};

  for (size_t chunk = 0; chunk < msg.size(); chunk += 64) {
    uint32_t w[64]{};
    for (int i = 0; i < 16; ++i) {
      const size_t base = chunk + static_cast<size_t>(i * 4);
      w[i] = (static_cast<uint32_t>(msg[base]) << 24) |
             (static_cast<uint32_t>(msg[base + 1]) << 16) |
             (static_cast<uint32_t>(msg[base + 2]) << 8) | static_cast<uint32_t>(msg[base + 3]);
    }
    for (int i = 16; i < 64; ++i) {
      const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
      const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
    uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];

    for (int i = 0; i < 64; ++i) {
      const uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
      const uint32_t ch = (e & f) ^ ((~e) & g);
      const uint32_t temp1 = hh + S1 + ch + kSha256K[i] + w[i];
      const uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
      const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      const uint32_t temp2 = S0 + maj;

      hh = g;
      g = f;
      f = e;
      e = d + temp1;
      d = c;
      c = b;
      b = a;
      a = temp1 + temp2;
    }

    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
    h[5] += f;
    h[6] += g;
    h[7] += hh;
  }

  std::string hex;
  hex.reserve(64);
  char buf[9];
  for (uint32_t word : h) {
    std::snprintf(buf, sizeof(buf), "%08x", word);
    hex += buf;
  }
  return hex;
}

std::string randomHexSalt() {
  std::random_device rd;
  std::mt19937_64 gen(rd());
  std::uniform_int_distribution<uint64_t> dist;
  char buf[17];
  std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(dist(gen)));
  return std::string(buf);
}

std::string signPayload(const std::string& payload) {
  const std::string secret = core::Config::instance().get("auth_secret", "clinic-default-secret");
  return sha256Hex(secret + ":" + payload);
}

bool constantTimeEquals(const std::string& a, const std::string& b) {
  if (a.size() != b.size()) {
    return false;
  }
  uint8_t diff = 0;
  for (size_t i = 0; i < a.size(); ++i) {
    diff |= static_cast<uint8_t>(a[i] ^ b[i]);
  }
  return diff == 0;
}

}  // namespace

AuthService::AuthService(IUserRepository& repo, const core::IClock& clock)
    : repo_(repo), clock_(clock) {}

User AuthService::registerUser(const std::string& username, const std::string& password,
                               const std::string& role, const std::string& full_name) {
  if (username.size() < 3) {
    throw std::invalid_argument("Username must be at least 3 characters");
  }
  if (password.size() < 6) {
    throw std::invalid_argument("Password must be at least 6 characters");
  }
  if (!isValidRole(role)) {
    throw std::invalid_argument("Invalid user role: " + role);
  }
  if (full_name.empty()) {
    throw std::invalid_argument("Full name cannot be empty");
  }
  if (repo_.findByUsername(username).has_value()) {
    throw std::runtime_error("Username already exists: " + username);
  }

  User user;
  user.username = username;
  user.passwordHash = hashPassword(password);
  user.role = role;
  user.fullName = full_name;
  user.active = true;
  return repo_.create(user);
}

AuthSession AuthService::login(const std::string& username, const std::string& password) const {
  auto user_opt = repo_.findByUsername(username);
  if (!user_opt.has_value() || !user_opt->active ||
      !verifyPassword(password, user_opt->passwordHash)) {
    throw std::runtime_error("Invalid username or password");
  }

  const std::string issued_at = clock_.nowIso();
  const std::string payload = std::to_string(user_opt->id) + "|" + user_opt->username + "|" +
                              user_opt->role + "|" + issued_at;
  const std::string signature = signPayload(payload);

  AuthSession session;
  session.token = payload + "." + signature;
  session.user = *user_opt;
  return session;
}

std::optional<User> AuthService::verifyToken(const std::string& token) const {
  const size_t dot_pos = token.rfind('.');
  if (dot_pos == std::string::npos || dot_pos == 0 || dot_pos + 1 >= token.size()) {
    return std::nullopt;
  }

  const std::string payload = token.substr(0, dot_pos);
  const std::string sig = token.substr(dot_pos + 1);
  if (!constantTimeEquals(signPayload(payload), sig)) {
    return std::nullopt;
  }

  const size_t sep = payload.find('|');
  if (sep == std::string::npos) {
    return std::nullopt;
  }

  try {
    const int user_id = std::stoi(payload.substr(0, sep));
    auto user_opt = repo_.findById(user_id);
    if (!user_opt.has_value() || !user_opt->active) {
      return std::nullopt;
    }
    return user_opt;
  } catch (const std::exception&) {
    return std::nullopt;
  }
}

std::vector<User> AuthService::listUsers() const {
  return repo_.findAll();
}

std::string AuthService::hashPassword(const std::string& password) {
  const std::string salt = randomHexSalt();
  return salt + "$" + sha256Hex(salt + ":" + password);
}

bool AuthService::verifyPassword(const std::string& password, const std::string& stored_hash) {
  const size_t dollar = stored_hash.find('$');
  if (dollar == std::string::npos) {
    return false;
  }
  const std::string salt = stored_hash.substr(0, dollar);
  const std::string expected = stored_hash.substr(dollar + 1);
  return constantTimeEquals(sha256Hex(salt + ":" + password), expected);
}

bool AuthService::isValidRole(const std::string& role) {
  return role == "admin" || role == "receptionist" || role == "doctor" || role == "patient";
}

}  // namespace clinic::auth
