#include <http-parser.h>
#include <http-io.h>
#include <iostream>

int main(int argc, char* argv[]){
	std::unique_ptr<std::istream> in;

	if(argc == 2)
		in = HttpIO::openFile(std::string(argv[1]));
	else
		in = HttpIO::readStdin();

	ParseResult res = HttpParser::parse(*in);
	HttpIO::showMessage(res);
	return 0;
}
