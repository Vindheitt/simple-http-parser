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
	//std::vector<std::string> value;
	std::string value;
	bool isName(const std::string& s) const;
};


enum class ParseStatus {
	Ok,
	OkWithWarnings,
	Error
};
enum class HttpMessageType : std::uint8_t {
	Response,
	Request
};
enum class HttpMethod: std::uint8_t{
	GET,
	POST,
	PUT,
	PATCH,
	DELETE,
	HEAD,
	NONE
};
struct ParseResult {
	ParseStatus status = ParseStatus::Error;
	std::unique_ptr<HttpMessage> msg;
	std::string errors;
};
struct HttpVersion{
	uint8_t major;
	uint8_t minor;
};
//---------------------------------
class HttpMessage{
	friend class HttpParser;
	protected:
		HttpVersion version;
		std::vector<HttpHeader> headers;
		std::string body;
	public:
		HttpMessage() = default;
		virtual ~HttpMessage() = default;
		virtual HttpMessageType msgType() const = 0;
		HttpVersion getVersion() const;
		const std::vector<HttpHeader>& getHeaders() const;
		const std::string& getBody() const;
};
class HttpResponse: public HttpMessage{
	friend class HttpParser;
	private:
		int statusCode = 0;
		std::string reasonPhrase;
	public:
		HttpMessageType msgType() const override;
		int getStatusCode() const;
		const std::string& getReasonPhrase() const;
};
class HttpRequest: public HttpMessage{
	friend class HttpParser;
	private:
		HttpMethod method;
		std::string uri;
	public:
		HttpMessageType msgType() const override;
		HttpMethod getMethod() const;
		std::string getStrMethod() const;
		const std::string& getUri() const;
};
class HttpParser{
	public:
		static ParseResult parse(std::istream& message);
	private:
		static std::unique_ptr<HttpMessage> createMessage(std::istream& message);
		static std::vector <HttpHeader> parseHeaders(std::istream& message);
		static HttpHeader parseHeader(const std::string& line);
		static std::string parseBody(std::istream& line, const std::vector<HttpHeader>& headers);

		static std::string getHeader(std::istream& message);
		static std::string getHeader(const std::string& message);

		static HttpMethod parseMethod(const std::string& s);
		static HttpVersion parseVersion(const std::string& s);
		static int parseStatusCode(const std::string& s);
};
#endif
