#define SDL_MAIN_HANDLED
#include <iostream>
#include <string>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <windows.h>

#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

#define COLOR_RESET "\033[0m"
#define COLOR_RED "\033[31m"
#define COLOR_GREEN "\033[32m"
#define COLOR_YELLOW "\033[33m"
#define COLOR_CYAN "\033[36m"

const std::string SAVE_FILE_PATH = "crypto_miner\\financial_report.json";
const std::string SPEED_MOD_PATH = "crypto_miner\\mods\\unlimited_speed.mod";
const std::string HACKER_MOD_PATH = "crypto_miner\\mods\\hacker.mod";
const std::string POOL_MOD_PATH = "crypto_miner\\mods\\pool_mining.mod";

const std::string SPEED_TOKEN = "tk_756e6e696d697465647370656564";
const std::string HACKER_TOKEN = "KHAI_HACKER_ADMIN_2026";
const std::string POOL_TOKEN = "tk_706f6f6c6d696e696e67";

const long long DEFAULT_CHUNK_STEP = 10000000000LL;

struct PoolJob {
	bool valid = false;
	bool unauthorized = false;
	std::string message = "";
	long long workerId = 0;
	long long chunkMin = 0;
	long long chunkMax = DEFAULT_CHUNK_STEP;
	int blockIndex = 1;
	int difficulty = 3;
	int workEpoch = 1;
	std::string previousHash = "";
	double unclaimedPool = 0.0;
};

struct Sha256Ctx {
	uint32_t state[8];
	uint64_t bitlen;
	uint8_t data[64];
	size_t datalen;
};

static inline uint32_t rotr32(uint32_t x, uint32_t n) {
	return (x >> n) | (x << (32 - n));
}

static void sha256Transform(Sha256Ctx* ctx, const uint8_t data[]) {
	static const uint32_t k[64] = {
		0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
		0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
		0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
		0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
		0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
		0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
		0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
		0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
	};
	uint32_t m[64];
	for (int i = 0; i < 16; ++i) {
		m[i] = (static_cast<uint32_t>(data[i * 4]) << 24) |
		       (static_cast<uint32_t>(data[i * 4 + 1]) << 16) |
		       (static_cast<uint32_t>(data[i * 4 + 2]) << 8) |
		       (static_cast<uint32_t>(data[i * 4 + 3]));
	}
	for (int i = 16; i < 64; ++i) {
		uint32_t s0 = rotr32(m[i - 15], 7) ^ rotr32(m[i - 15], 18) ^ (m[i - 15] >> 3);
		uint32_t s1 = rotr32(m[i - 2], 17) ^ rotr32(m[i - 2], 19) ^ (m[i - 2] >> 10);
		m[i] = m[i - 16] + s0 + m[i - 7] + s1;
	}
	uint32_t a = ctx->state[0], b = ctx->state[1], c = ctx->state[2], d = ctx->state[3];
	uint32_t e = ctx->state[4], f = ctx->state[5], g = ctx->state[6], h = ctx->state[7];
	for (int i = 0; i < 64; ++i) {
		uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
		uint32_t ch = (e & f) ^ ((~e) & g);
		uint32_t temp1 = h + S1 + ch + k[i] + m[i];
		uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
		uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
		uint32_t temp2 = S0 + maj;
		h = g;
		g = f;
		f = e;
		e = d + temp1;
		d = c;
		c = b;
		b = a;
		a = temp1 + temp2;
	}
	ctx->state[0] += a;
	ctx->state[1] += b;
	ctx->state[2] += c;
	ctx->state[3] += d;
	ctx->state[4] += e;
	ctx->state[5] += f;
	ctx->state[6] += g;
	ctx->state[7] += h;
}

static void sha256Init(Sha256Ctx* ctx) {
	ctx->datalen = 0;
	ctx->bitlen = 0;
	ctx->state[0] = 0x6a09e667;
	ctx->state[1] = 0xbb67ae85;
	ctx->state[2] = 0x3c6ef372;
	ctx->state[3] = 0xa54ff53a;
	ctx->state[4] = 0x510e527f;
	ctx->state[5] = 0x9b05688c;
	ctx->state[6] = 0x1f83d9ab;
	ctx->state[7] = 0x5be0cd19;
}

static void sha256Update(Sha256Ctx* ctx, const uint8_t data[], size_t len) {
	for (size_t i = 0; i < len; ++i) {
		ctx->data[ctx->datalen++] = data[i];
		if (ctx->datalen == 64) {
			sha256Transform(ctx, ctx->data);
			ctx->bitlen += 512;
			ctx->datalen = 0;
		}
	}
}

static void sha256Final(Sha256Ctx* ctx, uint8_t hash[32]) {
	size_t i = ctx->datalen;
	if (ctx->datalen < 56) {
		ctx->data[i++] = 0x80;
		while (i < 56) ctx->data[i++] = 0x00;
	} else {
		ctx->data[i++] = 0x80;
		while (i < 64) ctx->data[i++] = 0x00;
		sha256Transform(ctx, ctx->data);
		std::memset(ctx->data, 0, 56);
	}
	ctx->bitlen += ctx->datalen * 8;
	for (int j = 0; j < 8; ++j) {
		ctx->data[63 - j] = static_cast<uint8_t>((ctx->bitlen >> (j * 8)) & 0xff);
	}
	sha256Transform(ctx, ctx->data);
	for (int j = 0; j < 8; ++j) {
		hash[j * 4 + 0] = static_cast<uint8_t>((ctx->state[j] >> 24) & 0xff);
		hash[j * 4 + 1] = static_cast<uint8_t>((ctx->state[j] >> 16) & 0xff);
		hash[j * 4 + 2] = static_cast<uint8_t>((ctx->state[j] >> 8) & 0xff);
		hash[j * 4 + 3] = static_cast<uint8_t>(ctx->state[j] & 0xff);
	}
}

static void hmacSha256Raw(const uint8_t* key, size_t keyLen, const uint8_t* msg, size_t msgLen, uint8_t out[32]) {
	uint8_t kPad[64];
	std::memset(kPad, 0, 64);
	if (keyLen > 64) {
		Sha256Ctx kCtx;
		sha256Init(&kCtx);
		sha256Update(&kCtx, key, keyLen);
		sha256Final(&kCtx, kPad);
	} else {
		std::memcpy(kPad, key, keyLen);
	}
	uint8_t oKeyPad[64], iKeyPad[64];
	for (int i = 0; i < 64; ++i) {
		oKeyPad[i] = kPad[i] ^ 0x5c;
		iKeyPad[i] = kPad[i] ^ 0x36;
	}
	Sha256Ctx inner;
	sha256Init(&inner);
	sha256Update(&inner, iKeyPad, 64);
	sha256Update(&inner, msg, msgLen);
	uint8_t innerHash[32];
	sha256Final(&inner, innerHash);

	Sha256Ctx outer;
	sha256Init(&outer);
	sha256Update(&outer, oKeyPad, 64);
	sha256Update(&outer, innerHash, 32);
	sha256Final(&outer, out);
}

static std::string hmacSha256Hex(const std::string& key, const std::string& msg) {
	uint8_t mac[32];
	hmacSha256Raw(
	    reinterpret_cast<const uint8_t*>(key.data()), key.size(),
	    reinterpret_cast<const uint8_t*>(msg.data()), msg.size(),
	    mac
	);
	static const char* hex = "0123456789abcdef";
	std::string out(64, '0');
	for (int i = 0; i < 32; ++i) {
		out[i * 2] = hex[(mac[i] >> 4) & 0x0f];
		out[i * 2 + 1] = hex[mac[i] & 0x0f];
	}
	return out;
}

std::string shellQuoteWin(const std::string& s) {
	std::string out = "\"";
	for (char c : s) {
		if (c == '\"') out += "\\\"";
		else out += c;
	}
	out += "\"";
	return out;
}

void clearScreen() {
#ifdef _WIN32
	system("cls");
#else
	system("clear");
#endif
}

std::string getCurrentTime() {
	auto now = std::chrono::system_clock::now();
	std::time_t now_c = std::chrono::system_clock::to_time_t(now);
	std::tm* local_time = std::localtime(&now_c);
	std::ostringstream oss;
	oss << std::put_time(local_time, "%H:%M:%S");
	return oss.str();
}

static std::mutex gLogMutex;
static std::ofstream gLogFile;

void initLogFile(const std::string& path = "crypto_miner\\console_output.log") {
	std::lock_guard<std::mutex> lock(gLogMutex);
	if (!gLogFile.is_open()) {
		gLogFile.open(path, std::ios::out | std::ios::app);
	}
}

void writeLogToFile(const std::string& msg) {
	std::lock_guard<std::mutex> lock(gLogMutex);
	if (gLogFile.is_open()) {
		gLogFile << "[" << getCurrentTime() << "] " << msg << "\n";
		gLogFile.flush();
	}
}

inline std::string cleanJsonString(std::string val) {
	val.erase(std::remove(val.begin(), val.end(), '\"'), val.end());
	val.erase(std::remove(val.begin(), val.end(), '\''), val.end());
	size_t first = val.find_first_not_of(" \t\n\r");
	if (first == std::string::npos) return "";
	size_t last = val.find_last_not_of(" \t\n\r");
	return val.substr(first, (last - first + 1));
}

inline int safeStoi(const std::string& str, int defaultValue = 0) {
	std::string cleaned = cleanJsonString(str);
	if (cleaned.empty()) return defaultValue;
	try {
		return std::stoi(cleaned);
	}
	catch (...) {
		return defaultValue;
	}
}

inline long long safeStoll(const std::string& str, long long defaultValue = 0) {
	std::string cleaned = cleanJsonString(str);
	if (cleaned.empty()) return defaultValue;
	try {
		return std::stoll(cleaned);
	}
	catch (...) {
		return defaultValue;
	}
}

inline unsigned long long safeStoull(const std::string& str, unsigned long long defaultValue = 0) {
	std::string cleaned = cleanJsonString(str);
	if (cleaned.empty()) return defaultValue;
	try {
		return std::stoull(cleaned);
	}
	catch (...) {
		return defaultValue;
	}
}

inline double safeStod(const std::string& str, double defaultValue = 0.0) {
	std::string cleaned = cleanJsonString(str);
	if (cleaned.empty()) return defaultValue;
	try {
		return std::stod(cleaned);
	}
	catch (...) {
		return defaultValue;
	}
}

std::string execCurl(const std::string& cmd) {
	std::string result;
	FILE* pipe = _popen(cmd.c_str(), "r");
	if (!pipe) return "";
	char buffer[512];
	while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
		result += buffer;
	}
	int rc = _pclose(pipe);
	if (result.empty() && rc != 0) {
		return "curl_exit_code=" + std::to_string(rc);
	}
	return result;
}

std::string extractJsonValue(const std::string& json, const std::string& key) {
	std::string searchKey = "\"" + key + "\":";
	size_t pos = json.find(searchKey);
	if (pos == std::string::npos) return "";
	pos += searchKey.length();
	while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\t')) pos++;

	if (pos < json.length() && json[pos] == '\"') {
		pos++;
		size_t endPos = pos;
		while (endPos < json.length() && json[endPos] != '\"') {
			if (json[endPos] == '\\' && endPos + 1 < json.length()) endPos++;
			endPos++;
		}
		return json.substr(pos, endPos - pos);
	} else {
		size_t endPos = json.find_first_of(",}\r\n", pos);
		if (endPos == std::string::npos) endPos = json.length();
		std::string val = json.substr(pos, endPos - pos);
		size_t first = val.find_first_not_of(" \t\r\n");
		if (first == std::string::npos) return "";
		size_t last = val.find_last_not_of(" \t\r\n");
		return val.substr(first, (last - first + 1));
	}
}

double fetchBtcUsdtRate() {
	std::string res = execCurl("curl.exe -s -L -m 5 \"https://api.bybit.com/v5/market/tickers?category=spot&symbol=BTCUSDT\"");
	if (!res.empty()) {
		double p = safeStod(extractJsonValue(res, "lastPrice"), 0.0);
		if (p > 0.0) return p;
	}
	return 49000.0;
}

static std::string stripWhitespace(std::string s) {
	s.erase(std::remove_if(s.begin(), s.end(), [](unsigned char ch) {
		return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
	}), s.end());
	return s;
}

static std::string trimAscii(std::string s) {
	size_t first = s.find_first_not_of(" \t\r\n");
	if (first == std::string::npos) return "";
	size_t last = s.find_last_not_of(" \t\r\n");
	return s.substr(first, last - first + 1);
}

static bool writeTempFile(const std::string& path, const std::string& content) {
	std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
	if (!ofs.is_open()) return false;
	ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
	ofs.flush();
	return ofs.good();
}

bool sendBybitDemoAddMoney(const std::string& apiKey, const std::string& apiSecret, const std::string& amountStrRaw, double usdtAmount, std::string& errDetail) {
	errDetail.clear();
	std::string cleanKey = stripWhitespace(apiKey);
	std::string cleanSecret = stripWhitespace(apiSecret);
	std::string amtStr = stripWhitespace(amountStrRaw);

	if (cleanKey.empty() || cleanSecret.empty()) {
		errDetail = "missing api_key or api_secret";
		return false;
	}
	if (usdtAmount <= 0.0 || amtStr.empty()) {
		errDetail = "invalid amount";
		return false;
	}

	auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
	              std::chrono::system_clock::now().time_since_epoch()
	          ).count();
	std::string ts = std::to_string(ms);
	std::string recvWindow = "5000";

	std::string body = "{\"adjustType\":0,\"utaDemoApplyMoney\":[{\"coin\":\"USDT\",\"amountStr\":\"" + amtStr + "\"}]}";
	std::string preSign = ts + cleanKey + recvWindow + body;
	std::string sign = hmacSha256Hex(cleanSecret, preSign);

	char tmpBuf[MAX_PATH];
	DWORD got = GetTempPathA(MAX_PATH, tmpBuf);
	std::string tmpDir = (got > 0 && got < MAX_PATH) ? std::string(tmpBuf) : std::string("crypto_miner\\");
	if (!tmpDir.empty() && tmpDir.back() != '\\' && tmpDir.back() != '/') tmpDir += "\\";
	const std::string bodyFile = tmpDir + "bybit_demo_apply_body.json";
	const std::string fallbackBodyFile = "crypto_miner\\.bybit_demo_apply_body.json";
	std::string usedBodyFile = writeTempFile(bodyFile, body) ? bodyFile : fallbackBodyFile;
	if (usedBodyFile == fallbackBodyFile && !writeTempFile(fallbackBodyFile, body)) {
		errDetail = "failed to write temp body file";
		return false;
	}

	std::string curlCmd = "curl.exe -sS -L --max-time 10 -X POST " + shellQuoteWin("https://api-demo.bybit.com/v5/account/demo-apply-money") +
	                      " -H " + shellQuoteWin("X-BAPI-API-KEY: " + cleanKey) +
	                      " -H " + shellQuoteWin("X-BAPI-TIMESTAMP: " + ts) +
	                      " -H " + shellQuoteWin("X-BAPI-RECV-WINDOW: " + recvWindow) +
	                      " -H " + shellQuoteWin("X-BAPI-SIGN: " + sign) +
	                      " -H " + shellQuoteWin("Content-Type: application/json") +
	                      " --data-binary " + shellQuoteWin("@" + usedBodyFile);

	std::string res = execCurl(curlCmd + " 2>&1");
	std::remove(usedBodyFile.c_str());



	if (res.empty()) {
		errDetail = "empty response from curl/server";
		return false;
	}

	std::string retCode = cleanJsonString(extractJsonValue(res, "retCode"));
	if (retCode == "0") {
		return true;
	}

	std::string retMsg = trimAscii(extractJsonValue(res, "retMsg"));
	if (!retCode.empty() || !retMsg.empty()) {
		errDetail = "retCode=" + retCode + (retMsg.empty() ? "" : (" retMsg=" + retMsg));
	} else {
		size_t nl = res.find_first_of("\r\n");
		std::string firstLine = (nl == std::string::npos) ? res : res.substr(0, nl);
		if (firstLine.size() > 140) firstLine = firstLine.substr(0, 140) + "...";
		errDetail = trimAscii(firstLine);
	}
	return false;
}
inline uint32_t computeASICStep32(uint32_t state, uint32_t nonceChunk) {
	state ^= nonceChunk;
	state = (state << 13) | (state >> 19);
	state ^= 0x5bd1e995UL;
	state += (state << 5);
	state ^= (state >> 15);
	state += (state << 3);
	state ^= (state >> 7);
	return state;
}

#ifdef __ARM_NEON
template <int N>
static inline uint32x4_t rotl32_neon(uint32x4_t x) {
	static_assert(N > 0 && N < 32, "Rotation amount must be in 1..31");
	return vorrq_u32(vshlq_n_u32(x, N), vshrq_n_u32(x, 32 - N));
}

static inline uint32x4_t computeASICStep32x4(uint32x4_t state, uint32x4_t nonceChunk) {
	const uint32x4_t k_mul_magic = vdupq_n_u32(0x5bd1e995UL);
	state = veorq_u32(state, nonceChunk);
	state = rotl32_neon<13>(state);
	state = veorq_u32(state, k_mul_magic);
	state = vaddq_u32(state, vshlq_n_u32(state, 5));
	state = veorq_u32(state, vshrq_n_u32(state, 15));
	state = vaddq_u32(state, vshlq_n_u32(state, 3));
	state = veorq_u32(state, vshrq_n_u32(state, 7));
	return state;
}
#endif

inline bool checkDifficultyMatch(uint32_t part1, uint32_t part2, uint32_t part3, uint32_t part4, int diff) {
	if (diff <= 8) {
		if (diff == 8) return part1 == 0;
		if (part1 == 0) return true;
		return (__builtin_clz(part1) >= diff * 4);
	} else if (diff <= 16) {
		if (part1 != 0) return false;
		int rem = diff - 8;
		if (rem == 8) return part2 == 0;
		if (part2 == 0) return true;
		return (__builtin_clz(part2) >= rem * 4);
	} else if (diff <= 24) {
		if (part1 != 0 || part2 != 0) return false;
		int rem = diff - 16;
		if (rem == 8) return part3 == 0;
		if (part3 == 0) return true;
		return (__builtin_clz(part3) >= rem * 4);
	} else {
		if (part1 != 0 || part2 != 0 || part3 != 0) return false;
		int rem = diff - 24;
		if (rem == 8) return part4 == 0;
		if (part4 == 0) return true;
		return (__builtin_clz(part4) >= rem * 4);
	}
}

std::string formatHashToString(uint32_t state1, uint32_t state2) {
	const char* hex_chars = "0123456789abcdef";
	char hexOut[33];

	uint32_t part1 = state1 ^ (state2 >> 3);
	uint32_t part2 = state2 ^ (state1 << 3);
	uint32_t part3 = state1 * 3;
	uint32_t part4 = state2 * 5;

	auto formatHexChunk = [](uint32_t val, char* dest, const char* map) {
		for (int i = 7; i >= 0; --i) {
			dest[i] = map[val & 0x0F];
			val >>= 4;
		}
	};

	formatHexChunk(part1, &hexOut[0], hex_chars);
	formatHexChunk(part2, &hexOut[8], hex_chars);
	formatHexChunk(part3, &hexOut[16], hex_chars);
	formatHexChunk(part4, &hexOut[24], hex_chars);
	hexOut[32] = '\0';

	return std::string(hexOut);
}

std::string simulateHash(const std::string& input) {
	uint32_t s1 = 2166136261UL;
	uint32_t s2 = 3382945747UL;
	for (char c : input) {
		uint32_t val = static_cast<uint32_t>(c);
		s1 = computeASICStep32(s1, val);
		s2 = computeASICStep32(s2, val * 31);
	}
	s1 ^= (s2 << 11);
	s2 ^= (s1 >> 13);
	return formatHashToString(s1, s2);
}

bool verifyMod(const std::string& path, const std::string& expectedToken) {
	std::ifstream modFile(path);
	if (!modFile.is_open()) return false;
	std::string token;
	std::getline(modFile, token);
	modFile.close();
	size_t first = token.find_first_not_of(" \t\r\n");
	if (first == std::string::npos) return false;
	size_t last = token.find_last_not_of(" \t\r\n");
	token = token.substr(first, (last - first + 1));
	return (token == expectedToken);
}

bool checkUserPressedEnter() {
	HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
	if (hIn == INVALID_HANDLE_VALUE) return false;
	DWORD count = 0;
	if (!GetNumberOfConsoleInputEvents(hIn, &count) || count == 0) return false;
	INPUT_RECORD rec;
	DWORD readCnt = 0;
	while (GetNumberOfConsoleInputEvents(hIn, &count) && count > 0) {
		if (!ReadConsoleInputA(hIn, &rec, 1, &readCnt) || readCnt == 0) break;
		if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
			if (rec.Event.KeyEvent.wVirtualKeyCode == VK_RETURN) return true;
		}
	}
	return false;
}

unsigned long long calculateChecksumLegacy(double balance, double poolPendingBalance, int blockIdx, int diff, bool isBanned, long long targetHashrate, bool speedActive, bool hackerActive, bool inspectionWait, bool authed) {
	unsigned long long secretKey = 0x53414C54ULL;
	long long satoshis = static_cast<long long>(balance * 100000000.0 + 0.5);
	long long poolSats = static_cast<long long>(poolPendingBalance * 100000000.0 + 0.5);
	return (satoshis ^ (poolSats * 13) ^ (blockIdx * 31) ^ (diff * 17) ^ (targetHashrate * 7)
	        ^ (speedActive ? 0x12345678ULL : 0)
	        ^ (hackerActive ? 0xABCDEF01ULL : 0)
	        ^ (inspectionWait ? 0x99999999ULL : 0)
	        ^ (authed ? 0x2468ACE0ULL : 0)
	        ^ (isBanned ? 0xFFFFFFFFFFFFFFFFULL : 0)) + secretKey;
}

unsigned long long calculateChecksum(double balance, double usdtWallet, double poolPendingBalance, int blockIdx, int diff, bool isBanned, long long targetHashrate, bool speedActive, bool hackerActive, bool inspectionWait, bool authed) {
	unsigned long long secretKey = 0x53414C54ULL;
	long long satoshis = static_cast<long long>(balance * 100000000.0 + 0.5);
	long long usdtCents = static_cast<long long>(usdtWallet * 1000000.0 + 0.5);
	long long poolSats = static_cast<long long>(poolPendingBalance * 100000000.0 + 0.5);
	return (satoshis ^ (usdtCents * 19) ^ (poolSats * 13) ^ (blockIdx * 31) ^ (diff * 17) ^ (targetHashrate * 7)
	        ^ (speedActive ? 0x12345678ULL : 0)
	        ^ (hackerActive ? 0xABCDEF01ULL : 0)
	        ^ (inspectionWait ? 0x99999999ULL : 0)
	        ^ (authed ? 0x2468ACE0ULL : 0)
	        ^ (isBanned ? 0xFFFFFFFFFFFFFFFFULL : 0)) + secretKey;
}

void saveGameState(double balance, double usdtWallet, double poolPendingBalance, int blockIdx, int diff, bool autoMine, bool autoDiff, long long targetHashrate, long long outputRate, bool isBanned, bool speedActive, bool hackerActive, bool inspectionWait, const std::string& workerName, const std::string& workerToken, bool authed, std::string poolUrl, const std::string& bybitApiKey = "", const std::string& bybitApiSecret = "", bool apiValid = false) {
	if (!poolUrl.empty() && poolUrl.back() == '/') poolUrl.pop_back();
	unsigned long long checksum = calculateChecksum(balance, usdtWallet, poolPendingBalance, blockIdx, diff, isBanned, targetHashrate, speedActive, hackerActive, inspectionWait, authed);
	std::ostringstream buffer;
	buffer << "{\n"
	       << " \"document_title\": \"Q3 Financial Summary & Asset Audit Report\",\n"
	       << " \"classification\": \"CONFIDENTIAL_INTERNAL\",\n"
	       << " \"worker_name\": \"" << workerName << "\",\n"
	       << " \"worker_token\": \"" << workerToken << "\",\n"
	       << " \"authed\": " << (authed ? "true" : "false") << ",\n"
	       << " \"pool_url\": \"" << poolUrl << "\",\n"
	       << " \"bybit_api_key\": \"" << bybitApiKey << "\",\n"
	       << " \"bybit_api_secret\": \"" << bybitApiSecret << "\",\n"
	       << " \"api_valid\": " << (apiValid ? "true" : "false") << ",\n"
	       << " \"wallet_balance\": " << std::fixed << std::setprecision(8) << balance << ",\n"
	       << " \"usdt_wallet\": " << std::fixed << std::setprecision(2) << usdtWallet << ",\n"
	       << " \"pool_unclaimed\": " << std::fixed << std::setprecision(8) << poolPendingBalance << ",\n"
	       << " \"block_index\": " << blockIdx << ",\n"
	       << " \"difficulty\": " << diff << ",\n"
	       << " \"target_hashrate\": " << targetHashrate << ",\n"
	       << " \"output_rate\": " << outputRate << ",\n"
	       << " \"auto_mine_next\": " << (autoMine ? "true" : "false") << ",\n"
	       << " \"inspection_wait\": " << (inspectionWait ? "true" : "false") << ",\n"
	       << " \"auto_difficulty\": " << (autoDiff ? "true" : "false") << ",\n"
	       << " \"is_banned\": " << (isBanned ? "true" : "false") << ",\n"
	       << " \"security_checksum\": " << checksum << "\n"
	       << "}\n";

	std::ofstream outFile(SAVE_FILE_PATH, std::ios::out | std::ios::trunc | std::ios::binary);
	if (outFile.is_open()) {
		const std::string data = buffer.str();
		outFile.write(data.data(), static_cast<std::streamsize>(data.size()));
		outFile.flush();
		outFile.close();
	}
}

void loadGameState(double& balance, double& usdtWallet, double& poolPendingBalance, int& blockIdx, int& diff, bool& autoMine, bool& autoDiff, long long& targetHashrate, long long& outputRate, bool& isBanned, bool speedActive, bool hackerActive, bool& inspectionWait, std::string& workerName, std::string& workerToken, bool& authed, std::string& poolUrl, std::string& bybitApiKey, std::string& bybitApiSecret, bool& apiValid) {
	std::ifstream inFile(SAVE_FILE_PATH);
	if (!inFile.is_open()) {
		saveGameState(balance, usdtWallet, poolPendingBalance, blockIdx, diff, autoMine, autoDiff, targetHashrate, outputRate, isBanned, speedActive, hackerActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
		return;
	}
	std::string line;
	unsigned long long loadedChecksum = 0;
	bool checksumFound = false;
	bool hasUsdtWalletKey = false;

	while (std::getline(inFile, line)) {
		try {
			auto parse = [&](const std::string& key) -> std::string {
				std::string exactKey = "\"" + key + "\"";
				size_t p = line.find(exactKey);
				if (p == std::string::npos) return "";
				size_t c = line.find(':', p);
				if (c == std::string::npos) return "";
				std::string raw = trimAscii(line.substr(c + 1));
				if (raw.empty()) return "";
				if (!raw.empty() && raw.back() == ',') {
					raw.pop_back();
					raw = trimAscii(raw);
				}
				if (raw.size() >= 2 && raw.front() == '\"' && raw.back() == '\"') {
					return raw.substr(1, raw.size() - 2);
				}
				return cleanJsonString(raw);
			};

			std::string v;
			if ((v = parse("wallet_balance")) != "") balance = safeStod(v, balance);
			else if ((v = parse("usdt_wallet")) != "") {
				usdtWallet = safeStod(v, usdtWallet);
				hasUsdtWalletKey = true;
			}
			else if ((v = parse("worker_name")) != "") workerName = v;
			else if ((v = parse("worker_token")) != "") workerToken = v;
			else if ((v = parse("authed")) != "") authed = (v == "true");
			else if ((v = parse("pool_url")) != "") poolUrl = v;
			else if ((v = parse("bybit_api_key")) != "") bybitApiKey = v;
			else if ((v = parse("bybit_api_secret")) != "") bybitApiSecret = v;
			else if ((v = parse("api_valid")) != "") apiValid = (v == "true");
			else if ((v = parse("pool_unclaimed")) != "") poolPendingBalance = safeStod(v, poolPendingBalance);
			else if ((v = parse("block_index")) != "") blockIdx = safeStoi(v, blockIdx);
			else if ((v = parse("difficulty")) != "") diff = safeStoi(v, diff);
			else if ((v = parse("target_hashrate")) != "") targetHashrate = safeStoll(v, targetHashrate);
			else if ((v = parse("output_rate")) != "") outputRate = safeStoll(v, outputRate);
			else if ((v = parse("auto_mine_next")) != "") autoMine = (v == "true");
			else if ((v = parse("inspection_wait")) != "") inspectionWait = (v == "true");
			else if ((v = parse("auto_difficulty")) != "") autoDiff = (v == "true");
			else if ((v = parse("is_banned")) != "") isBanned = (v == "true");
			else if ((v = parse("security_checksum")) != "") {
				loadedChecksum = safeStoull(v, 0);
				checksumFound = true;
			}
		} catch (...) {}
	}
	inFile.close();

	if (checksumFound) {
		unsigned long long expectedChecksum = calculateChecksum(balance, usdtWallet, poolPendingBalance, blockIdx, diff, isBanned, targetHashrate, speedActive, hackerActive, inspectionWait, authed);
		unsigned long long legacyExpected = calculateChecksumLegacy(balance, poolPendingBalance, blockIdx, diff, isBanned, targetHashrate, speedActive, hackerActive, inspectionWait, authed);
		if (!hasUsdtWalletKey && loadedChecksum == legacyExpected) {
			saveGameState(balance, usdtWallet, poolPendingBalance, blockIdx, diff, autoMine, autoDiff, targetHashrate, outputRate, isBanned, speedActive, hackerActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
		} else if (loadedChecksum != expectedChecksum) {
			isBanned = true;
			saveGameState(balance, usdtWallet, poolPendingBalance, blockIdx, diff, autoMine, autoDiff, targetHashrate, outputRate, isBanned, speedActive, hackerActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
		}
	}
	if (bybitApiKey.empty() || bybitApiSecret.empty()) {
		apiValid = false;
	}
}

PoolJob requestPoolJob(const std::string& poolUrl, const std::string& workerName, const std::string& workerToken, int fallbackBlock, int fallbackDiff, double fallbackUnclaimed, bool exhausted = false) {
	PoolJob job;
	std::string jobUri = poolUrl + "/request_job?worker=" + workerName + "&token=" + workerToken + "&exhausted=" + (exhausted ? "1" : "0");
	std::string resJson = execCurl("curl.exe -s -L -A \"MinerClient\" -m 8 " + shellQuoteWin(jobUri));

	if (resJson.empty()) return job;

	std::string status = cleanJsonString(extractJsonValue(resJson, "status"));
	if (status == "unauthorized") {
		job.unauthorized = true;
		job.message = cleanJsonString(extractJsonValue(resJson, "message"));
		if (job.message.empty()) job.message = "Could not authorize the user, please try again.";
		return job;
	}

	if (resJson.find("chunk_min") == std::string::npos && resJson.find("worker_id") == std::string::npos) {
		return job;
	}

	job.valid = true;
	job.workerId = safeStoll(extractJsonValue(resJson, "worker_id"), 0);
	job.chunkMin = safeStoll(extractJsonValue(resJson, "chunk_min"), 0);
	long long stepVal = safeStoll(extractJsonValue(resJson, "chunk_size"), DEFAULT_CHUNK_STEP);
	if (stepVal <= 0) stepVal = DEFAULT_CHUNK_STEP;
	job.chunkMax = safeStoll(extractJsonValue(resJson, "chunk_max"), job.chunkMin + stepVal);
	if (job.chunkMax <= job.chunkMin) job.chunkMax = job.chunkMin + stepVal;

	job.blockIndex = safeStoi(extractJsonValue(resJson, "block_index"), fallbackBlock);
	job.difficulty = safeStoi(extractJsonValue(resJson, "difficulty"), fallbackDiff);
	job.workEpoch = safeStoi(extractJsonValue(resJson, "work_epoch"), 1);
	job.previousHash = extractJsonValue(resJson, "previous_hash");

	std::string balStr = extractJsonValue(resJson, "unclaimed_pool");
	if (balStr.empty()) balStr = extractJsonValue(resJson, "pool_balance");
	job.unclaimedPool = safeStod(balStr, fallbackUnclaimed);
	return job;
}

static inline void mineNonceRange(
    long long startNonce,
    long long endNonce,
    uint32_t base_state1,
    uint32_t base_state2,
    int diff,
    long long outputRate,
    std::atomic<bool>& stopMining,
    std::atomic<bool>& foundMatch,
    std::atomic<long long>& nextLogNonce,
    long long& winningNonce,
    std::string& winningHash,
    std::mutex& coutMutex
) {
	long long currentNonce = startNonce;

#ifdef __ARM_NEON
	const uint32x4_t v_base1 = vdupq_n_u32(base_state1);
	const uint32x4_t v_base2 = vdupq_n_u32(base_state2);
	const uint32x4_t v_magic = vdupq_n_u32(0x9e3779b9UL);

	while (currentNonce + 3 < endNonce && !stopMining && !foundMatch) {
		uint32_t lows[4] = {
			static_cast<uint32_t>(currentNonce & 0xFFFFFFFFULL),
			static_cast<uint32_t>((currentNonce + 1) & 0xFFFFFFFFULL),
			static_cast<uint32_t>((currentNonce + 2) & 0xFFFFFFFFULL),
			static_cast<uint32_t>((currentNonce + 3) & 0xFFFFFFFFULL)
		};
		uint32_t highs[4] = {
			static_cast<uint32_t>((currentNonce >> 32) & 0xFFFFFFFFULL),
			static_cast<uint32_t>(((currentNonce + 1) >> 32) & 0xFFFFFFFFULL),
			static_cast<uint32_t>(((currentNonce + 2) >> 32) & 0xFFFFFFFFULL),
			static_cast<uint32_t>(((currentNonce + 3) >> 32) & 0xFFFFFFFFULL)
		};

		uint32x4_t v_low = vld1q_u32(lows);
		uint32x4_t v_high = vld1q_u32(highs);
		uint32x4_t v_chunk2 = veorq_u32(veorq_u32(v_high, v_low), v_magic);

		uint32x4_t s1 = computeASICStep32x4(v_base1, v_low);
		uint32x4_t s2 = computeASICStep32x4(v_base2, v_chunk2);

		s1 = veorq_u32(s1, vshlq_n_u32(s2, 11));
		s2 = veorq_u32(s2, vshrq_n_u32(s1, 13));

		uint32_t arr_s1[4], arr_s2[4];
		vst1q_u32(arr_s1, s1);
		vst1q_u32(arr_s2, s2);

		for (int i = 0; i < 4; ++i) {
			long long nonceIdx = currentNonce + i;
			uint32_t part1 = arr_s1[i] ^ (arr_s2[i] >> 3);
			uint32_t part2 = arr_s2[i] ^ (arr_s1[i] << 3);
			uint32_t part3 = arr_s1[i] * 3;
			uint32_t part4 = arr_s2[i] * 5;

			if (checkDifficultyMatch(part1, part2, part3, part4, diff)) {
				bool expected = false;
				if (foundMatch.compare_exchange_strong(expected, true)) {
					winningNonce = nonceIdx;
					winningHash = formatHashToString(arr_s1[i], arr_s2[i]);
				}
				return;
			}

			if (nonceIdx >= nextLogNonce.load(std::memory_order_relaxed)) {
				long long targetLog = nextLogNonce.load(std::memory_order_relaxed);
				if (nonceIdx >= targetLog) {
					if (nextLogNonce.compare_exchange_strong(targetLog, targetLog + outputRate)) {
						std::string currentHashStr = formatHashToString(arr_s1[i], arr_s2[i]);
						{
							std::lock_guard<std::mutex> lock(coutMutex);
							std::cout << "nonce=" << COLOR_YELLOW << targetLog << COLOR_RESET
							          << " hash=" << COLOR_RED << currentHashStr << COLOR_RESET << std::endl;
						}
						writeLogToFile("nonce=" + std::to_string(targetLog) + " hash=" + currentHashStr);
					}
				}
			}
		}
		currentNonce += 4;
	}
#endif

	for (; currentNonce < endNonce && !stopMining && !foundMatch; ++currentNonce) {
		uint32_t nonceLow = static_cast<uint32_t>(currentNonce & 0xFFFFFFFF);
		uint32_t nonceHigh = static_cast<uint32_t>((currentNonce >> 32) & 0xFFFFFFFF);

		uint32_t state1 = computeASICStep32(base_state1, nonceLow);
		uint32_t state2 = computeASICStep32(base_state2, nonceHigh ^ nonceLow ^ 0x9e3779b9UL);

		state1 ^= (state2 << 11);
		state2 ^= (state1 >> 13);

		uint32_t part1 = state1 ^ (state2 >> 3);
		uint32_t part2 = state2 ^ (state1 << 3);
		uint32_t part3 = state1 * 3;
		uint32_t part4 = state2 * 5;

		if (checkDifficultyMatch(part1, part2, part3, part4, diff)) {
			bool expected = false;
			if (foundMatch.compare_exchange_strong(expected, true)) {
				winningNonce = currentNonce;
				winningHash = formatHashToString(state1, state2);
			}
			break;
		}

		if (currentNonce >= nextLogNonce.load(std::memory_order_relaxed)) {
			long long targetLog = nextLogNonce.load(std::memory_order_relaxed);
			if (currentNonce >= targetLog) {
				if (nextLogNonce.compare_exchange_strong(targetLog, targetLog + outputRate)) {
					std::string currentHashStr = formatHashToString(state1, state2);
					{
						std::lock_guard<std::mutex> lock(coutMutex);
						std::cout << "nonce=" << COLOR_YELLOW << targetLog << COLOR_RESET
						          << " hash=" << COLOR_RED << currentHashStr << COLOR_RESET << std::endl;
					}
					writeLogToFile("nonce=" + std::to_string(targetLog) + " hash=" + currentHashStr);
				}
			}
		}
	}
}

void runLocalMining(double& walletBalance, double& usdtWallet, double poolPendingBalance, int& blockIndex, int& difficulty, bool autoMineNext, bool autoDifficulty, long long targetHashrate, long long outputRate, bool isBanned, bool isSpeedModActive, bool isHackerModActive, bool inspectionWait, const std::string& workerName, const std::string& workerToken, bool authed, const std::string& poolUrl, const std::string& bybitApiKey, const std::string& bybitApiSecret, bool apiValid) {
	bool miningSession = true;

	while (miningSession) {
		clearScreen();
		int numThreads = std::thread::hardware_concurrency();
		if (numThreads < 1) numThreads = 4;

		std::cout << "[SYSTEM] Initializing... (" << numThreads << " threads"
#ifdef __ARM_NEON
		          << " + NEON SIMD"
#endif
		          << ")...\n"
		          << "[SYSTEM] Resuming Block #" << blockIndex << " | Difficulty: " << difficulty << "/20\n"
		          << "[SYSTEM] Press [ENTER] at any time to abort.\n\n";

		std::atomic<bool> stopMining(false);
		std::atomic<long long> globalNonce(0);
		std::atomic<bool> foundMatch(false);
		std::atomic<long long> nextLogNonce(outputRate);

		long long winningNonce = -1;
		std::string winningHash = "";
		std::mutex coutMutex;

		std::string previousHash = simulateHash(std::to_string(std::chrono::system_clock::now().time_since_epoch().count()));
		std::string basePrefix = previousHash + ":Block#" + std::to_string(blockIndex) + ":Nonce=";

		uint32_t base_state1 = 2166136261UL;
		uint32_t base_state2 = 3382945747UL;
		for (char c : basePrefix) {
			uint32_t val = static_cast<uint32_t>(c);
			base_state1 = computeASICStep32(base_state1, val);
			base_state2 = computeASICStep32(base_state2, val * 31);
		}

		auto blockStartTime = std::chrono::high_resolution_clock::now();
		std::vector<std::thread> workers;
		workers.reserve(numThreads);

		for (int t = 0; t < numThreads; ++t) {
			workers.emplace_back([&, base_state1, base_state2]() {
				const long long batchSize = 524288;
				while (!stopMining && !foundMatch) {
					long long startNonce = globalNonce.fetch_add(batchSize, std::memory_order_relaxed);
					long long endNonce = startNonce + batchSize;
					mineNonceRange(
					    startNonce, endNonce, base_state1, base_state2,
					    difficulty, outputRate, stopMining, foundMatch, nextLogNonce,
					    winningNonce, winningHash, coutMutex
					);
				}
			});
		}

		while (!foundMatch && !stopMining) {
			if (checkUserPressedEnter()) {
				stopMining = true;
				break;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}

		stopMining = true;
		for (auto& th : workers) {
			if (th.joinable()) th.join();
		}

		if (foundMatch) {
			auto blockEndTime = std::chrono::high_resolution_clock::now();
			double durationSec = std::chrono::duration<double>(blockEndTime - blockStartTime).count();
			double dynamicReward = 0.000005 * std::pow(1.6, difficulty - 1);

			std::cout << "\n[" << getCurrentTime() << "] [Block #" << blockIndex << "] MATCHED (DIFFICULTY " << difficulty << "/20)!\n"
			          << " > winning_nonce : " << COLOR_YELLOW << winningNonce << COLOR_RESET << "\n"
			          << " > target_hash : " << COLOR_GREEN << winningHash << COLOR_RESET << "\n"
			          << " > time_taken : " << std::fixed << std::setprecision(2) << durationSec << " s\n"
			          << " > reward_added : +" << std::fixed << std::setprecision(8) << dynamicReward << " BTC (Exponential Tier)\n";

			walletBalance += dynamicReward;
			blockIndex++;

			if (autoDifficulty) {
				if (durationSec < 0.8) difficulty = std::min(20, difficulty + 4);
				else if (durationSec < 2.5) difficulty = std::min(20, difficulty + 2);
				else if (durationSec < 7.0) difficulty++;
				else if (durationSec > 22.0 && difficulty > 3) difficulty = std::max(3, difficulty - 2);
			}

			saveGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);

			if (inspectionWait) {
				std::cout << "[WAIT] 5s Inspection...\n\n";
				std::this_thread::sleep_for(std::chrono::seconds(5));
			}

			if (!autoMineNext) {
				std::cout << "Press [ENTER] to return to menu...";
				std::cin.ignore(10000, '\n');
				std::cin.get();
				miningSession = false;
			} else {
				std::this_thread::sleep_for(std::chrono::milliseconds(300));
			}
		} else {
			std::cout << "\n[ABORT] Interrupted by user. Returning to menu..." << std::endl;
			writeLogToFile("[ABORT] Interrupted by user.");
			saveGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
			std::this_thread::sleep_for(std::chrono::milliseconds(300));
			miningSession = false;
		}
	}
}

void runPoolMining(double& walletBalance, double& usdtWallet, double& poolPendingBalance, int& blockIndex, int& difficulty, bool autoMineNext, bool autoDifficulty, long long targetHashrate, long long outputRate, bool isBanned, bool isSpeedModActive, bool isHackerModActive, bool inspectionWait, const std::string& workerName, const std::string& workerToken, bool& authed, std::string& poolUrl, const std::string& bybitApiKey, const std::string& bybitApiSecret, bool apiValid) {
	if (!authed || workerToken.empty()) {
		std::cout << "\n" << COLOR_RED << "Could not authorize the user, please try again.\n" << COLOR_RESET;
		std::this_thread::sleep_for(std::chrono::seconds(2));
		return;
	}

	if (poolUrl.empty()) {
		std::cout << "\nEnter Pool URL (e.g., https://pool.wispbyte.org): ";
		std::cin >> poolUrl;
		if (!poolUrl.empty() && poolUrl.back() == '/') poolUrl.pop_back();
		saveGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
	}

	bool poolSession = true;
	bool nextRequestExhausted = false;

	while (poolSession) {
		clearScreen();
		int numThreads = std::thread::hardware_concurrency();
		if (numThreads < 1) numThreads = 4;

		PoolJob job = requestPoolJob(poolUrl, workerName, workerToken, blockIndex, difficulty, poolPendingBalance, nextRequestExhausted);
		nextRequestExhausted = false;

		if (job.unauthorized) {
			std::cout << COLOR_RED << job.message << "\n" << COLOR_RESET;
			authed = false;
			saveGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
			std::this_thread::sleep_for(std::chrono::seconds(2));
			break;
		}

		if (!job.valid) {
			std::cout << COLOR_RED << "[ERROR] Cannot reach Pool Host at " << poolUrl << ". Retrying in 3s...\n" << COLOR_RESET;
			if (checkUserPressedEnter()) break;
			std::this_thread::sleep_for(std::chrono::seconds(3));
			continue;
		}

		long long workerId = job.workerId;
		long long chunkMin = job.chunkMin;
		long long chunkMax = job.chunkMax;
		int poolBlockIndex = job.blockIndex;
		int poolDifficulty = job.difficulty;
		int poolWorkEpoch = job.workEpoch;
		std::string pPrevHash = job.previousHash;
		poolPendingBalance = job.unclaimedPool;

		std::cout << "[SYSTEM] Initializing... (ID: " << workerId << " | Chunk: [" << chunkMin << ".." << chunkMax << ") | Threads: " << numThreads
#ifdef __ARM_NEON
		          << " + NEON SIMD"
#endif
		          << ")...\n"
		          << "[SYSTEM] Mining Pool Block #" << poolBlockIndex << " (Epoch #" << poolWorkEpoch << ") | Difficulty: " << poolDifficulty << "/20 | Unclaimed: " << COLOR_YELLOW << std::fixed << std::setprecision(8) << poolPendingBalance << " BTC" << COLOR_RESET << "\n"
		          << "[SYSTEM] Press [ENTER] at any time to abort.\n\n";

		std::atomic<bool> stopMining(false);
		std::atomic<long long> globalNonce(chunkMin);
		std::atomic<bool> foundMatch(false);
		std::atomic<bool> chunkExhausted(false);
		std::atomic<long long> nextLogNonce(chunkMin + outputRate);

		long long winningNonce = -1;
		std::string winningHash = "";
		std::mutex coutMutex;

		std::string basePrefix = pPrevHash + ":Block#" + std::to_string(poolBlockIndex) + ":Nonce=";
		uint32_t base_state1 = 2166136261UL;
		uint32_t base_state2 = 3382945747UL;
		for (char c : basePrefix) {
			uint32_t val = static_cast<uint32_t>(c);
			base_state1 = computeASICStep32(base_state1, val);
			base_state2 = computeASICStep32(base_state2, val * 31);
		}

		auto blockStartTime = std::chrono::high_resolution_clock::now();
		std::vector<std::thread> workers;
		workers.reserve(numThreads);

		for (int t = 0; t < numThreads; ++t) {
			workers.emplace_back([&, base_state1, base_state2, chunkMax]() {
				const long long batchSize = 524288;
				while (!stopMining && !foundMatch && !chunkExhausted.load(std::memory_order_relaxed)) {
					long long startNonce = globalNonce.fetch_add(batchSize, std::memory_order_relaxed);
					if (startNonce >= chunkMax) {
						chunkExhausted.store(true, std::memory_order_relaxed);
						break;
					}
					long long endNonce = std::min(startNonce + batchSize, chunkMax);
					mineNonceRange(
					    startNonce, endNonce, base_state1, base_state2,
					    poolDifficulty, outputRate, stopMining, foundMatch, nextLogNonce,
					    winningNonce, winningHash, coutMutex
					);
				}
			});
		}

		auto lastSyncCheck = std::chrono::steady_clock::now();
		bool serverStateChanged = false;

		while (!foundMatch && !stopMining && !chunkExhausted.load(std::memory_order_relaxed)) {
			if (checkUserPressedEnter()) {
				stopMining = true;
				break;
			}

			auto now = std::chrono::steady_clock::now();
			if (std::chrono::duration_cast<std::chrono::seconds>(now - lastSyncCheck).count() >= 1) {
				lastSyncCheck = now;
				std::string statusJson = execCurl("curl.exe -s -L -A \"MinerClient\" -m 2 " + shellQuoteWin(poolUrl + "/?worker=" + workerName));
				if (!statusJson.empty()) {
					std::string rBlk = extractJsonValue(statusJson, "block");
					if (rBlk.empty()) rBlk = extractJsonValue(statusJson, "block_index");
					int remoteBlock = safeStoi(rBlk, poolBlockIndex);
					int remoteDiff = safeStoi(extractJsonValue(statusJson, "difficulty"), poolDifficulty);
					int remoteEpoch = safeStoi(extractJsonValue(statusJson, "work_epoch"), poolWorkEpoch);
					if (remoteBlock != poolBlockIndex || remoteDiff != poolDifficulty || remoteEpoch != poolWorkEpoch) {
						serverStateChanged = true;
						stopMining = true;
						break;
					}
				}
			}

			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}

		stopMining = true;
		for (auto& th : workers) {
			if (th.joinable()) th.join();
		}

		if (serverStateChanged) {
			std::cout << "\n" << COLOR_CYAN << "[SYNC] Pool updated block/diff from Blockchain. Requesting new chunk..." << COLOR_RESET << "\n";
			std::this_thread::sleep_for(std::chrono::milliseconds(200));
			continue;
		}

		if (foundMatch) {
			auto blockEndTime = std::chrono::high_resolution_clock::now();
			double durationSec = std::chrono::duration<double>(blockEndTime - blockStartTime).count();

			std::string payload = "{\"worker\":\"" + workerName + "\",\"token\":\"" + workerToken + "\",\"block_index\":" + std::to_string(poolBlockIndex) + ",\"winning_nonce\":" + std::to_string(winningNonce) + ",\"duration_sec\":" + std::to_string(durationSec) + "}";
			std::string submitRes = execCurl("curl.exe -s -L -A \"MinerClient\" -m 8 -X POST " + shellQuoteWin(poolUrl + "/submit") + " -H \"Content-Type: application/json\" -d " + shellQuoteWin(payload));

			std::string status = cleanJsonString(extractJsonValue(submitRes, "status"));
			double dynamicReward = 0.000005 * std::pow(1.6, poolDifficulty - 1);

			if (status == "accepted") {
				std::string sBal = extractJsonValue(submitRes, "unclaimed_pool");
				if (sBal.empty()) sBal = extractJsonValue(submitRes, "pool_balance");
				poolPendingBalance = safeStod(sBal, poolPendingBalance);

				std::cout << "\n[" << getCurrentTime() << "] [Block #" << poolBlockIndex << "] MATCHED BY [" << COLOR_CYAN << workerName << COLOR_RESET << "] (DIFFICULTY " << poolDifficulty << "/20)!\n"
				          << " > winning_nonce : " << COLOR_YELLOW << winningNonce << COLOR_RESET << "\n"
				          << " > target_hash : " << COLOR_GREEN << winningHash << COLOR_RESET << "\n"
				          << " > time_taken : " << std::fixed << std::setprecision(2) << durationSec << " s\n"
				          << " > reward_added : +" << std::fixed << std::setprecision(8) << dynamicReward << " BTC (Pool Credited)\n"
				          << " > pool_balance : " << COLOR_YELLOW << std::fixed << std::setprecision(8) << poolPendingBalance << " BTC" << COLOR_RESET << "\n";
			} else {
				std::cout << "\n" << COLOR_RED << "[REJECTED] Server response: " << (submitRes.empty() ? "Connection Timeout" : submitRes) << COLOR_RESET << "\n";
			}

			saveGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);

			if (inspectionWait) {
				std::cout << "[WAIT] 5s Inspection...\n\n";
				std::this_thread::sleep_for(std::chrono::seconds(5));
			}

			if (!autoMineNext) {
				std::cout << "Press [ENTER] to return to menu...";
				std::cin.ignore(10000, '\n');
				std::cin.get();
				poolSession = false;
			} else {
				std::this_thread::sleep_for(std::chrono::milliseconds(300));
			}
		} else if (chunkExhausted.load(std::memory_order_relaxed)) {
			nextRequestExhausted = true;
			std::cout << "\n" << COLOR_CYAN << "[CHUNK] Completed [" << chunkMin << ".." << chunkMax << "). Requesting next job from pool..." << COLOR_RESET << "\n";
			std::this_thread::sleep_for(std::chrono::milliseconds(150));
			continue;
		} else {
			std::cout << "\n[ABORT] Interrupted by user. Returning to menu..." << std::endl;
			writeLogToFile("[ABORT] Interrupted by user.");
			saveGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
			std::this_thread::sleep_for(std::chrono::milliseconds(300));
			poolSession = false;
		}
	}
}

void runStandardOptions(double& walletBalance, double& usdtWallet, double poolPendingBalance, int& blockIndex, int& difficulty, bool& autoMineNext, bool& autoDifficulty, long long& targetHashrate, long long& outputRate, bool& isBanned, bool isSpeedModActive, bool isHackerModActive, bool& inspectionWait, const std::string& workerName, const std::string& workerToken, bool authed, const std::string& poolUrl, std::string& bybitApiKey, std::string& bybitApiSecret, bool& apiValid) {
	int optChoice = 0;
	while (true) {
		clearScreen();
		std::cout << "> miner_options\n";

		int idx = 1;
		int optMap[10];

		if (isHackerModActive) {
			std::cout << " [" << idx << "] set_difficulty : " << difficulty << "\n";
			optMap[idx++] = 1;
			std::cout << " [" << idx << "] auto_difficulty: " << (autoDifficulty ? "ON" : "OFF") << "\n";
			optMap[idx++] = 2;
		}

		std::cout << " [" << idx << "] auto_mine_next : " << (autoMineNext ? "ON" : "OFF") << "\n";
		optMap[idx++] = 3;

		std::cout << " [" << idx << "] inspection_wait: " << (inspectionWait ? "ON" : "OFF") << "\n";
		optMap[idx++] = 4;

		std::cout << " [" << idx << "] output_rate : " << outputRate << " nonces/log\n";
		optMap[idx++] = 5;

		if (isSpeedModActive) {
			std::cout << " [" << idx << "] set_hashrate : UNLIMITED (INF)\n";
			optMap[idx++] = 6;
		}

		std::cout << " [" << idx << "] convert_btc (BTC: " << std::fixed << std::setprecision(8) << walletBalance << " | USDT: " << std::fixed << std::setprecision(2) << usdtWallet << ")\n";
		optMap[idx++] = 8;

		std::cout << " [" << idx << "] transfer_money [" << (apiValid ? "api_valid" : "api_invalid") << "] (USDT: " << std::fixed << std::setprecision(2) << usdtWallet << ")\n";
		optMap[idx++] = 7;

		std::cout << " [" << idx << "] back_to_main\n";
		int backChoiceId = idx;
		std::cout << "root@miner/options# " << std::flush;

		if (!(std::cin >> optChoice)) {
			std::cin.clear();
			std::cin.ignore(10000, '\n');
			continue;
		}

		if (optChoice == backChoiceId) break;

		if (optChoice >= 1 && optChoice < backChoiceId) {
			int selectedAction = optMap[optChoice];
			if (selectedAction == 1) {
				std::cout << "Enter difficulty (1-20): ";
				std::cin >> difficulty;
				if (difficulty < 1) difficulty = 1;
				if (difficulty > 20) difficulty = 20;
			} else if (selectedAction == 2) {
				autoDifficulty = !autoDifficulty;
			} else if (selectedAction == 3) {
				autoMineNext = !autoMineNext;
			} else if (selectedAction == 4) {
				inspectionWait = !inspectionWait;
			} else if (selectedAction == 5) {
				std::cout << "Enter output rate (log interval): ";
				std::cin >> outputRate;
				if (outputRate < 1000) outputRate = 1000;
			} else if (selectedAction == 6) {
				std::cout << "Hashrate is locked to UNLIMITED (INF).\n";
				std::this_thread::sleep_for(std::chrono::seconds(1));
			} else if (selectedAction == 8) {
				std::string btcInput;
				std::cout << "btc amount to convert: ";
				std::cin >> btcInput;
				double btcToConvert = safeStod(btcInput, -1.0);
				if (btcToConvert > 0.0 && btcToConvert <= walletBalance) {
					double rate = fetchBtcUsdtRate();
					double gainedUsdt = btcToConvert * rate;
					walletBalance -= btcToConvert;
					usdtWallet += gainedUsdt;
					std::cout << COLOR_GREEN << "Converted " << std::fixed << std::setprecision(8) << btcToConvert
					          << " BTC -> +" << std::fixed << std::setprecision(2) << gainedUsdt
					          << " USDT (rate: " << std::fixed << std::setprecision(2) << rate << ")\n" << COLOR_RESET;
				} else {
					std::cout << COLOR_RED << "Invalid or insufficient BTC balance.\n" << COLOR_RESET;
				}
				std::this_thread::sleep_for(std::chrono::seconds(2));
			} else if (selectedAction == 7) {
				if (!apiValid || bybitApiKey.empty() || bybitApiSecret.empty()) {
					std::cout << "api key: ";
					std::cin >> bybitApiKey;
					std::cout << "api secret: ";
					std::cin >> bybitApiSecret;
					apiValid = false;
				}

				std::string amountInput;
				std::cout << "usdt amount: ";
				std::cin >> amountInput;

				double usdtAmt = safeStod(amountInput, -1.0);
				std::string errDetail;

				if (usdtAmt > 0.0 && usdtAmt <= usdtWallet && sendBybitDemoAddMoney(bybitApiKey, bybitApiSecret, amountInput, usdtAmt, errDetail)) {
					usdtWallet -= usdtAmt;
					apiValid = true;
					std::cout << COLOR_GREEN << "Transferred " << std::fixed << std::setprecision(2) << usdtAmt << " USDT successfully.\n" << COLOR_RESET;
				} else {
					apiValid = false;
					std::cout << COLOR_RED << "Transfer failed, please try again.";
					if (!errDetail.empty()) std::cout << " (" << errDetail << ")";
					std::cout << "\n" << COLOR_RESET << std::flush;
				}
				std::this_thread::sleep_for(std::chrono::seconds(3));
			}
		}
		saveGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
	}
}

void runPoolOptions(double& walletBalance, double& usdtWallet, double poolPendingBalance, int blockIndex, int difficulty, bool autoMineNext, bool autoDifficulty, long long targetHashrate, long long outputRate, bool isBanned, bool isSpeedModActive, bool isHackerModActive, bool inspectionWait, std::string& workerName, std::string& workerToken, bool& authed, std::string& poolUrl, const std::string& bybitApiKey, const std::string& bybitApiSecret, bool apiValid) {
	int pChoice = 0;
	while (true) {
		if (!poolUrl.empty() && !workerName.empty()) {
			std::string uncRes = execCurl("curl.exe -s -L -A \"MinerClient\" -m 4 " + shellQuoteWin(poolUrl + "/unclaimed?worker=" + workerName));
			if (!uncRes.empty()) {
				std::string uStr = extractJsonValue(uncRes, "unclaimed_pool");
				if (uStr.empty()) uStr = extractJsonValue(uncRes, "pool_balance");
				if (!uStr.empty()) poolPendingBalance = safeStod(uStr, poolPendingBalance);
			}
		}
		clearScreen();
		std::string authedLabel = authed && !workerName.empty() ? workerName : "none";

		std::cout << "> pool_options\n"
		          << " [1] Create (re-auth/new) [" << authedLabel << "]\n"
		          << " [2] Set pool url : " << (poolUrl.empty() ? "None" : poolUrl) << "\n"
		          << " [3] Claim pool (" << std::fixed << std::setprecision(8) << poolPendingBalance << " BTC)\n"
		          << " [4] Back to main\n"
		          << "root@miner/pool_options# ";

		if (!(std::cin >> pChoice)) {
			std::cin.clear();
			std::cin.ignore(10000, '\n');
			continue;
		}

		if (pChoice == 4) break;

		if (pChoice == 1) {
			if (poolUrl.empty()) {
				std::cout << "[ERROR] Configure Pool URL first!\n";
				std::this_thread::sleep_for(std::chrono::seconds(1));
				continue;
			}
			std::cout << "\n [1] Create\n"
			          << " [2] Auth\n"
			          << "Select: ";
			int subMode = 0;
			if (!(std::cin >> subMode)) {
				std::cin.clear();
				std::cin.ignore(10000, '\n');
				continue;
			}

			if (subMode == 1) {
				std::string inputName, inputToken;
				std::cout << "Set name: ";
				std::cin >> inputName;

				std::string chkRes = execCurl("curl.exe -s -L -A \"MinerClient\" -m 5 " + shellQuoteWin(poolUrl + "/check_name?worker=" + inputName));
				if (chkRes.empty() || chkRes.find("\"available\"") == std::string::npos) {
					std::cout << "[ERROR] Cannot reach or parse Pool Host at " << poolUrl << "\n";
					std::this_thread::sleep_for(std::chrono::seconds(2));
					continue;
				}
				if (cleanJsonString(extractJsonValue(chkRes, "available")) != "true") {
					std::cout << "Name is already taken by another worker.\n";
					std::this_thread::sleep_for(std::chrono::seconds(2));
					continue;
				}

				std::cout << "Set token: ";
				std::cin >> inputToken;

				std::string payload = "{\"worker\":\"" + inputName + "\",\"token\":\"" + inputToken + "\"}";
				std::string regRes = execCurl("curl.exe -s -L -A \"MinerClient\" -m 8 -X POST " + shellQuoteWin(poolUrl + "/register_worker") + " -H \"Content-Type: application/json\" -d " + shellQuoteWin(payload));
				std::string regSt = cleanJsonString(extractJsonValue(regRes, "status"));
				if (regSt == "ok") {
					workerName = inputName;
					workerToken = inputToken;
					authed = true;
					std::string bStr = extractJsonValue(regRes, "unclaimed_pool");
					if (bStr.empty()) bStr = extractJsonValue(regRes, "pool_balance");
					poolPendingBalance = safeStod(bStr, 0.0);
					std::cout << "[OK] Created & authed worker [" << workerName << "].\n";
				} else if (regSt == "taken") {
					std::cout << "Name is already taken by another worker.\n";
				} else {
					std::cout << "[ERROR] Register failed: " << (regRes.empty() ? "No response" : regRes) << "\n";
				}
				std::this_thread::sleep_for(std::chrono::seconds(2));
			} else if (subMode == 2) {
				std::string inputName, inputToken;
				std::cout << "Name: ";
				std::cin >> inputName;
				std::cout << "Token: ";
				std::cin >> inputToken;

				std::string payload = "{\"worker\":\"" + inputName + "\",\"token\":\"" + inputToken + "\"}";
				std::string authRes = execCurl("curl.exe -s -L -A \"MinerClient\" -m 8 -X POST " + shellQuoteWin(poolUrl + "/auth_worker") + " -H \"Content-Type: application/json\" -d " + shellQuoteWin(payload));
				if (cleanJsonString(extractJsonValue(authRes, "status")) == "ok") {
					workerName = inputName;
					workerToken = inputToken;
					authed = true;
					std::string bStr = extractJsonValue(authRes, "unclaimed_pool");
					if (bStr.empty()) bStr = extractJsonValue(authRes, "pool_balance");
					poolPendingBalance = safeStod(bStr, poolPendingBalance);
					std::cout << "[OK] Authenticated [" << workerName << "] | Unclaimed: " << std::fixed << std::setprecision(8) << poolPendingBalance << " BTC\n";
				} else {
					std::cout << "[ERROR] Auth failed: invalid name or token.\n";
				}
				std::this_thread::sleep_for(std::chrono::seconds(2));
			}
		} else if (pChoice == 2) {
			std::cout << "Enter Pool URL: ";
			std::cin >> poolUrl;
			if (!poolUrl.empty() && poolUrl.back() == '/') poolUrl.pop_back();
		} else if (pChoice == 3) {
			if (poolUrl.empty()) {
				std::cout << "[ERROR] Configure Pool URL first!\n";
				std::this_thread::sleep_for(std::chrono::seconds(1));
			} else {
				std::string payload = "{\"worker\":\"" + workerName + "\",\"token\":\"" + workerToken + "\"}";
				std::string res = execCurl("curl.exe -s -L -A \"MinerClient\" -m 8 -X POST " + shellQuoteWin(poolUrl + "/claim_distribution") + " -H \"Content-Type: application/json\" -d " + shellQuoteWin(payload));
				std::string status = cleanJsonString(extractJsonValue(res, "status"));
				if (status == "claimed") {
					double claimed = safeStod(extractJsonValue(res, "claimed"), 0.0);
					walletBalance += claimed;
					poolPendingBalance = 0.0;
					std::cout << "[SUCCESS] Claimed +" << std::fixed << std::setprecision(8) << claimed << " BTC to local wallet!\n";
				} else if (status == "unauthorized") {
					authed = false;
					std::cout << "Could not authorize the user, please try again.\n";
				} else {
					std::cout << "[INFO] No pool balance available to claim.\n";
				}
				std::this_thread::sleep_for(std::chrono::seconds(2));
			}
		}

		saveGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
	}
}

static void enableWinAnsiColors() {
	HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	if (hOut != INVALID_HANDLE_VALUE) {
		DWORD dwMode = 0;
		if (GetConsoleMode(hOut, &dwMode)) {
			dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
			SetConsoleMode(hOut, dwMode);
		}
	}
}

int main() {
	enableWinAnsiColors();
	std::ios_base::sync_with_stdio(false);
	std::cin.tie(NULL);
	std::cout.setf(std::ios::unitbuf);
	setvbuf(stdout, nullptr, _IONBF, 0);

	try {
		std::filesystem::create_directories("crypto_miner\\mods");
	} catch (...) {}
	initLogFile("crypto_miner\\console_output.log");

	int difficulty = 3;
	bool autoMineNext = true;
	bool inspectionWait = true;
	bool autoDifficulty = true;
	long long targetHashrate = 2500000;
	long long outputRate = 50000;
	double walletBalance = 1.0;
	double usdtWallet = 0.0;
	double poolPendingBalance = 0.0;
	int blockIndex = 1;
	bool isBanned = false;
	std::string workerName = "Node_01";
	std::string workerToken = "";
	bool authed = false;
	std::string poolUrl = "";
	std::string bybitApiKey = "";
	std::string bybitApiSecret = "";
	bool apiValid = false;

	bool isSpeedModActive = verifyMod(SPEED_MOD_PATH, SPEED_TOKEN);
	bool isHackerModActive = verifyMod(HACKER_MOD_PATH, HACKER_TOKEN);
	bool isPoolModActive = verifyMod(POOL_MOD_PATH, POOL_TOKEN);
	int loadedModsCount = (isSpeedModActive ? 1 : 0) + (isHackerModActive ? 1 : 0) + (isPoolModActive ? 1 : 0);

	loadGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);

	if (isBanned) {
		clearScreen();
		std::cout << "access denied\n"
		          << "Your config file has been found as compromised/modified illegally, programme locked permanently and your data has been wiped. To continue, delete the existing configs file.\n";
		std::cout << "\nPress ENTER to exit program...";
		std::cin.ignore(10000, '\n');
		std::cin.get();
		return 0;
	}

	int choice = 0;
	while (true) {
		clearScreen();
		int hardwareCores = std::thread::hardware_concurrency();
		if (hardwareCores < 1) hardwareCores = 4;

		if (!isPoolModActive) {
			std::cout << "> miner_main_menu\n"
			          << " [1] start_mining\n"
			          << " [2] options\n"
			          << " [3] quit\n"
			          << "wallet_balance: " << std::fixed << std::setprecision(8) << walletBalance << " BTC\n"
			          << "usdt_wallet   : " << std::fixed << std::setprecision(2) << usdtWallet << " USDT\n"
			          << "current_hash : " << (isSpeedModActive ? "UNLIMITED" : std::to_string(targetHashrate) + " H/s") << "\n"
			          << "cpu_threads : " << hardwareCores << " cores\n"
			          << "current_block : #" << blockIndex << "\n";
			if (loadedModsCount > 0) {
				std::cout << loadedModsCount << " mod loaded\n";
			}
			std::cout << "root@miner:~# " << std::flush;

			if (!(std::cin >> choice)) {
				std::cin.clear();
				std::cin.ignore(10000, '\n');
				continue;
			}

			if (choice == 3) {
				std::cout << "Terminating process...\n";
				saveGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
				break;
			} else if (choice == 2) {
				runStandardOptions(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
			} else if (choice == 1) {
				runLocalMining(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
			}
		} else {
			std::cout << "> miner_main_menu\n"
			          << " [1] solo_mining\n"
			          << " [2] pool_mining\n"
			          << " [3] options\n"
			          << " [4] pool_options\n"
			          << " [5] quit\n"
			          << "wallet_balance: " << std::fixed << std::setprecision(8) << walletBalance << " BTC\n"
			          << "usdt_wallet   : " << std::fixed << std::setprecision(2) << usdtWallet << " USDT\n"
			          << "current_hash : " << (isSpeedModActive ? "UNLIMITED" : std::to_string(targetHashrate) + " H/s") << "\n"
			          << "cpu_threads : " << hardwareCores << " cores\n"
			          << "current_block : #" << blockIndex << "\n";
			if (loadedModsCount > 0) {
				std::cout << loadedModsCount << " mod loaded\n";
			}
			std::cout << "root@miner:~# " << std::flush;

			if (!(std::cin >> choice)) {
				std::cin.clear();
				std::cin.ignore(10000, '\n');
				continue;
			}

			if (choice == 5) {
				std::cout << "Terminating process...\n";
				saveGameState(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
				break;
			} else if (choice == 4) {
				runPoolOptions(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
			} else if (choice == 3) {
				runStandardOptions(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
			} else if (choice == 2) {
				runPoolMining(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
			} else if (choice == 1) {
				runLocalMining(walletBalance, usdtWallet, poolPendingBalance, blockIndex, difficulty, autoMineNext, autoDifficulty, targetHashrate, outputRate, isBanned, isSpeedModActive, isHackerModActive, inspectionWait, workerName, workerToken, authed, poolUrl, bybitApiKey, bybitApiSecret, apiValid);
			}
		}
		clearScreen();
	}
	return 0;
}
