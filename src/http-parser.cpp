#include <cstddef>
#include <cstdint>
#include <http-parser.h>
#include <istream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

HttpMessageType HttpRequest::msgType()  const { return HttpMessageType::Request;  }
HttpMessageType HttpResponse::msgType() const { return HttpMessageType::Response; }

ParseResult HttpParser::parse(std::istream& message){
	ParseResult result;
	try{ result.msg = createMessage(message); }
	catch (const std::runtime_error &e) {
		result.errors = e.what();
		return result;
	}
	try{
		result.msg->headers = parseHeaders(message);
	}
	catch(const std::runtime_error &e){
		result.errors = e.what();
		result.msg = nullptr;
		return result;
	}

	try{
		result.msg->body = parseBody(message, result.msg->headers);
	}
	catch(const std::runtime_error &e) {
		result.errors = e.what();
		result.msg = nullptr;
		return result;
	}

	result.status = ParseStatus::Ok;
	return result;
}
std::unique_ptr<HttpMessage> HttpParser::createMessage(std::istream& message){
	std::string header;

	try{ header = getHeader(message); }
	catch(const std::runtime_error& e){
		throw std::runtime_error(std::string("Invalid HTTP-format") + e.what());
	}

	std::istringstream startLine(header);

	std::vector<std::string> parts;
	std::string token;

	while (startLine >> token)
		parts.push_back(token);

	if(parts.size() < 2)
		throw std::runtime_error("Invalid HTTP-StartLine format");

	HttpMethod m;
	std::unique_ptr<HttpMessage> msg;
	if((m = parseMethod(parts.at(0))) != HttpMethod::NONE && parts.size() == 3){
		std::unique_ptr<HttpRequest> tmpPtr = std::make_unique<HttpRequest>();
		msg = std::make_unique<HttpRequest>();
		tmpPtr->method = m;
		tmpPtr->uri = parts.at(1);

		try{ tmpPtr->version = parseVersion(parts.at(2)); }
		catch(std::runtime_error &e){
			throw std::runtime_error(std::string("Error create httpRequest: ") + e.what());
		}
		msg = std::move(tmpPtr);
	}
	else{
		HttpVersion v;
		try{ v = parseVersion(parts.at(0)); }
		catch(std::runtime_error &e){
			throw std::runtime_error(std::string("Error create httpResponse: ") + e.what());
		}

		std::unique_ptr<HttpResponse> tmpPtr = std::make_unique<HttpResponse>();
		tmpPtr->version = v;
		try{
			tmpPtr->statusCode = parseStatusCode(parts.at(1));
		}
		catch(const std::runtime_error &e){
			throw std::runtime_error(std::string("Error create httpResponse: ") + e.what());
		}
		for(std::size_t i = 2; i < parts.size(); i++)
			tmpPtr->reasonPhrase += parts.at(i) + (i != parts.size() - 1 ? " " : "");
		msg = std::move(tmpPtr);
	}
	return msg;
}
std::vector<HttpHeader> HttpParser::parseHeaders(std::istream& message){
	std::string currentHeader;
	std::vector<HttpHeader> headers;
	while(true){
		try {
			currentHeader = getHeader(message);
			if(currentHeader.empty())
				break;
		}
		catch (const std::runtime_error &e) {
			throw std::runtime_error(std::string("Failed parsed headers: ") +  e.what());
		}

		try{
			headers.push_back(parseHeader(currentHeader));
		}
		catch(const std::runtime_error &e){
			throw std::runtime_error(std::string("Failed parsed headers: ") +  e.what());
		}
	}
	return headers;
}
HttpHeader HttpParser::parseHeader(const std::string& line){
	HttpHeader header;
	std::size_t pos = line.find(':');
	if (pos == std::string::npos)
		throw std::runtime_error("Invalid format: expect <name>: <value>");

	header.name = line.substr(0, pos);
	header.value = line.substr(pos + 1);
	if(header.name.empty())
		throw std::runtime_error("Emtpy header name");
	if(header.value.empty())
		throw std::runtime_error("Emtpy header value");
	if(header.value[0] == ' ')
		header.value = header.value.substr(1);

	// std::string tmpValue = line;
	// do{
	// 	tmpValue = tmpValue.substr(pos + 1);
	// 	pos = tmpValue.find(',');
	// 	if (pos == std::string::npos){
	// 		header.value.push_back(tmpValue);
	// 		break;
	// 	}
	// 	std::string tmpAddValue = tmpValue.substr(0, pos);
	// 	header.value.push_back(tmpAddValue);
	// }while(!tmpValue.empty());

	return header;
}
std::string HttpParser::parseBody(std::istream&  line, std::vector<HttpHeader> headers){
	size_t ContentLength = 0;
	size_t headerSize = headers.size();
	for(size_t i = 0; i < headerSize; i++){
		HttpHeader tmp = headers.at(i);
		if(tmp.name == "Transfer-Encoding")
			throw std::runtime_error("Transfer-Encoding: chunked not supported");
	}

	for(size_t i = 0; i < headerSize; i++){
		HttpHeader tmp = headers.at(i);
		if(tmp.name != "Content-Length") continue;

		try{
			std::size_t pos;
			//int tmpCheck = stoi(tmp.value.at(0), &pos);
			int tmpCheck = stoi(tmp.value, &pos);
			if (pos != tmp.value.size()) throw std::runtime_error("Invalid Content-Length format");
			if (tmpCheck < 0) throw std::runtime_error("Invalid Content-Length format: less than zero");
			ContentLength = tmpCheck;
		}
		catch(const std::invalid_argument& err){ throw std::runtime_error("Invalid Content-Length format"); }
		catch(const std::out_of_range& err) { throw std::runtime_error("Invalid Content-Length format"); }
	}
	std::string body(ContentLength, '\0');

	line.read(body.data(), static_cast<std::streamsize>(ContentLength));
	if(line.gcount() != ContentLength)
		throw std::runtime_error("Body less than expected");
	return body;
}
HttpVersion HttpParser::parseVersion(const std::string& s){
	HttpVersion v;
	std::size_t pos = s.find('/');
	if (pos == std::string::npos) throw std::runtime_error(std::string("Invalid version format"));

	std::string proto = s.substr(0, pos);
	if(proto != "HTTP") throw std::runtime_error(std::string("Invalid version format"));

	std::string version = s.substr(pos + 1);
	pos = version.find('.');
	if (pos == std::string::npos) throw std::runtime_error(std::string("Invalid version format"));

	std::string majorStr = version.substr(0, pos);
	std::string minorStr = version.substr(pos + 1);

	try {
		pos = 0;
		int tmp;
		tmp = std::stoi(majorStr, &pos);
		if(pos != majorStr.size()) throw std::runtime_error(std::string("Invalid version format"));
		if(tmp <= 0) throw std::runtime_error(std::string("Invalid version format. Major version can not be less than or equale zero"));
		if(tmp > 255) throw std::runtime_error(std::string("Invalid version format. Major overflow"));
		v.major = static_cast<uint8_t>(tmp);

		pos = 0;
		tmp = std::stoi(minorStr, &pos);
		if(pos != minorStr.size()) throw std::runtime_error(std::string("Invalid version format"));
		if(tmp < 0) throw std::runtime_error(std::string("Invalid version format. Minor version can not be less than zero"));
		if(tmp > 255) throw std::runtime_error(std::string("Invalid version format. Major overflow"));
		v.minor = static_cast<uint8_t>(tmp);

		return v;
	}
	catch(const std::invalid_argument& err){ throw std::runtime_error(std::string("Invalid version format")); }
	catch(const std::out_of_range& err) { throw std::runtime_error(std::string("Invalid version format")); }
}
HttpMethod HttpParser::parseMethod(const std::string& s){
	if(s == "GET")   return HttpMethod::GET;
	if(s == "POST")  return HttpMethod::POST;
	if(s == "PUT")   return HttpMethod::PUT;
	if(s == "PATCH") return HttpMethod::PATCH;
	if(s == "DELETE")return HttpMethod::DELETE;
	if(s == "HEAD")  return HttpMethod::HEAD;

	return HttpMethod::NONE;
}
int HttpParser::parseStatusCode(std::string& s){
	int statusCode;
	try{
		std::size_t pos;
		statusCode = std::stoi(s, &pos);
		if (pos != s.size())
			throw std::runtime_error(std::string("Error create httpResponse:"));
	}
	catch(const std::invalid_argument& e){
		throw std::runtime_error(std::string("Error create httpResponse: ") + e.what());
	}
	catch(const std::out_of_range& e) {
		throw std::runtime_error(std::string("Error create httpResponse: ") + e.what());
	}

	if(statusCode < 100 || statusCode > 599)
		throw std::runtime_error("Error create message: Invalid status code");
	return statusCode;
}
std::string HttpParser::getHeader(const std::string& message){
	std::string header;
	std::istringstream tmp(message);
	return getHeader(tmp);
}
std::string HttpParser::getHeader(std::istream& message){
	std::string header;
	if (!std::getline(message, header))
		throw std::runtime_error("unexpected EOF");
	if (header.empty())
		throw std::runtime_error("empty line");
	if (header.back() != '\r')
		throw std::runtime_error("bare LF");
	header.pop_back();
	return header;
}
//-----------------------------------------
HttpVersion HttpMessage::getVersion()const{ return version; }
const std::vector<HttpHeader>& HttpMessage::getHeaders()const{ return headers; };
const std::string& HttpMessage::getBody() const{ return body; };
int HttpResponse::getStatusCode() const{ return statusCode; };
const std::string& HttpResponse::getReasonPhrase() const{ return reasonPhrase; };
HttpMethod HttpRequest::getMethod() const{ return method; };
const std::string HttpRequest::getStrMethod() const{
	switch (method) {
		case(HttpMethod::GET):    return "GET";
		case(HttpMethod::POST):   return "POST";
		case(HttpMethod::PUT):    return "PUT";
		case(HttpMethod::PATCH):  return "PATCH";
		case(HttpMethod::DELETE): return "DELETE";
		case(HttpMethod::HEAD):   return "HEAD";
		default: return "";
	}
}
const std::string& HttpRequest::getUri() const{ return uri; };
//-----------------------------------------
