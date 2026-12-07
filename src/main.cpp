#include <http-parser.h>
#include <http-io.h>
#include <iostream>
#include <fstream>

int main(int argc, char* argv[]){
	std::ifstream file;
	if (argc == 2) {
		file.open(argv[1], std::ios::binary);
		if (!file) { throw std::runtime_error(std::string("Can not open file: ") + argv[1]); }
	}

	std::istream& in = ((argc == 2) ? file : std::cin);

	ParseResult res = HttpParser::parse(in);
	HttpOut::showMessage(res);
	return 0;
}
