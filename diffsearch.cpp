#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>

void usage(std::ostream& stream, const char* progname)
{
	stream << "Usage: " << progname << " <original_value> <changed_value> <file1> <file2>\n";
	stream << "\nValues are hex bytes (big-endian), length inferred from input.\n";
	stream << "  0x0110  ->  01 10\n";
	stream << "  001     ->  00 01\n";
	stream << "  fade    ->  fa de\n";
}

static std::vector<uint8_t> parseHex(const std::string& s)
{
	std::string hex = s;
	if (hex.size() >= 2 && hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X'))
		hex = hex.substr(2);
	if (hex.empty()) {
		std::cerr << "Error: empty value\n";
		exit(1);
	}
	for (char c : hex) {
		if (!isxdigit(c)) {
			std::cerr << "Error: invalid hex character '" << c << "' in '" << s << "'\n";
			exit(1);
		}
	}
	if (hex.size() % 2 != 0)
		hex = "0" + hex;

	std::vector<uint8_t> bytes;
	bytes.reserve(hex.size() / 2);
	for (size_t i = 0; i < hex.size(); i += 2)
		bytes.push_back((uint8_t)std::stoul(hex.substr(i, 2), nullptr, 16));
	return bytes;
}

static std::vector<uint8_t> readFile(const char* path)
{
	std::ifstream f(path, std::ios::binary);
	if (!f) {
		std::cerr << "Error: cannot open file: " << path << "\n";
		exit(1);
	}
	return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), {});
}

int main(int argc, char** argv)
{
	if (argc != 5) {
		usage(std::cerr, argv[0]);
		return 1;
	}

	std::vector<uint8_t> original = parseHex(argv[1]);
	std::vector<uint8_t> changed  = parseHex(argv[2]);

	if (original.size() != changed.size()) {
		std::cerr << "Error: original and changed values must have the same byte length ("
		          << original.size() << " vs " << changed.size() << ")\n";
		return 1;
	}
	if (original == changed) {
		std::cerr << "Error: original and changed values are identical\n";
		return 1;
	}

	std::vector<uint8_t> file1 = readFile(argv[3]);
	std::vector<uint8_t> file2 = readFile(argv[4]);

	if (file1.size() != file2.size())
		std::cerr << "Warning: files have different sizes ("
		          << file1.size() << " vs " << file2.size() << "), searching common region\n";

	size_t len       = original.size();
	size_t searchLen = std::min(file1.size(), file2.size());

	if (len > searchLen) {
		std::cerr << "Error: search value (" << len << " bytes) is longer than files\n";
		return 1;
	}

	int found = 0;
	for (size_t i = 0; i <= searchLen - len; i++) {
		if (!std::equal(original.begin(), original.end(), file1.begin() + i))
			continue;
		if (!std::equal(changed.begin(), changed.end(), file2.begin() + i))
			continue;

		std::cout << "[0x" << std::hex << std::setw(8) << std::setfill('0') << i << "]: ";
		for (uint8_t b : original)
			std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)b;
		std::cout << " -> ";
		for (uint8_t b : changed)
			std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)b;
		std::cout << "\n";
		found++;
	}

	if (found == 0) {
		std::cerr << "No matches found\n";
		return 1;
	}

	return 0;
}
