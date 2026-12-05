#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#include <cstdint>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

class HttpMessage;
//---------------------------------
struct HttpHeader{
	std::string name;
	std::vector<std::string> value;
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
	std::vector<std::string> errors;
};
//---------------------------------
class HttpMessage{
	friend class HttpParser;
	protected:
		double protocolVersion;
		std::vector<HttpHeader> headers;
		std::string body;
	public:
		HttpMessage() = default;
		virtual ~HttpMessage() = default;
		virtual HttpMessageType msgType() const = 0;
		double getVersion() const;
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
		const std::string getStrMethod() const;
		const std::string& getUri() const;
};
class HttpParser{
	public:
		static ParseResult parse(std::istream& message);
	private:
		static std::unique_ptr<HttpMessage> createMessage(std::istream& message);
		static HttpHeader parseHeaders(const std::string& line);
		static std::string parseBody(std::istream& line, std::vector<HttpHeader> headers);

		static std::string getHeader(std::istream& message);
		static std::string getHeader(const std::string& message);

		static HttpMethod getMethod(const std::string& s);
		static double getHttpVersion(const std::string& s);

};
class HttpIO{
	public:
		static void getMessage(std::string& msg);
		static void getMessage(std::istream& msg);
		static void getMessage(std::ifstream& msg);

		static void showMessage(ParseResult& res);

		static void showTitle(HttpRequest& msg);
		static void showTitle(HttpResponse& msg);
};
//---------------------------------
#endif
