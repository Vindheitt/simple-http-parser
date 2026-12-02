#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class HttpMessage;
//---------------------------------
struct HttpHeader{
	std::string name;
	std::string value;
};
enum class ParseStatus {
    Error,
    Ok,
    OkWithWarnings
};
enum class MessageType : std::uint8_t {
    Response,
    Request
};
struct ParseResult {
    ParseStatus status = ParseStatus::Error;
    MessageType msgType = MessageType::Request;
    std::unique_ptr<HttpMessage> msg;
    std::vector<std::string> errors;
};
//---------------------------------
class HttpMessage{
	friend class HttpParser;
	protected:
		std::string protocolVersion;
		std::vector<HttpHeader> headers;
		std::string body;
	public:
		HttpMessage() = default;
		virtual ~HttpMessage() = default;
};
class HttpResponse: public HttpMessage{
	friend class HttpParser;
	private:
		int statusCode = 0;
		std::string reasonPhrase;
};
class HttpRequest: public HttpMessage{
	friend class HttpParser;
	private:
		std::string method;
		std::string uri;

};
class HttpParser{
	public:
		static ParseResult parse(const std::string& message);

};
//---------------------------------
#endif
