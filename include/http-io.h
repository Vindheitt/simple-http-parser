#ifndef HTTP_IO_H
#define HTTP_IO_H

#include <http-parser.h>

class HttpIO{
	public:
		static std::unique_ptr<std::istream> openFile(const std::string& path);
		static std::unique_ptr<std::istream> readStdin();
		// static std::istream& getMessage(std::istream& msg);
		// static std::istream& getMessage(std::ifstream& msg);

		static void showMessage(ParseResult& res);

		static void showTitle(HttpRequest& msg);
		static void showTitle(HttpResponse& msg);
};
#endif
