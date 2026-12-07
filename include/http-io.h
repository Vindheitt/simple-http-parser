#ifndef HTTP_IO_H
#define HTTP_IO_H

#include <http-parser.h>

class HttpOut{
	public:
		static void showMessage(const ParseResult& res);
		static void showErr(const ParseResult& res);

		static void showTitle(const HttpRequest& msg);
		static void showTitle(const HttpResponse& msg);

		static void showVersion(const HttpMessage& msg);

		static void showHeaders(const HttpMessage& msg);
};
#endif
