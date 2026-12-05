#include <http-parser.h>
#include <fstream>
#include <iostream>

int main(int argc, char* argv[]){
	if(argc != 2){
		std::cout << "usage: ./http-parser <file>\n";
		return -1;
	}
	std::ifstream file(argv[1]);
	ParseResult res = HttpParser::parse(file);
	HttpIO::showMessage(*res.msg);
	return 0;
}
