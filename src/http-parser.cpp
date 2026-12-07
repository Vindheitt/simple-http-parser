#include <cstddef>
//#include <cstdint>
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
	result.msg = createMessage(message);
	if(result.msg == nullptr)
		return result;
	std::string currentHeader;
	while(true){
		try { currentHeader = getHeader(message); }
		catch (const std::runtime_error &e) { break; }

		try{ result.msg->headers.push_back(parseHeaders(currentHeader)); }
		catch(const std::runtime_error &e) { throw e; }
	}

	try{
		result.msg->body = parseBody(message, result.msg->headers);
	}catch(const std::runtime_error &e) {
		result.msg = nullptr;
		//add errors
		return result;
	}

	result.status = ParseStatus::Ok;
	return result;
}
std::unique_ptr<HttpMessage> HttpParser::createMessage(std::istream& message){
	std::string header;

	try{ header = getHeader(message); }
	catch(const std::runtime_error& e){ throw std::runtime_error(std::string("Invalid HTTP-format") + e.what()); }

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
		catch(std::runtime_error &e){ throw std::runtime_error(std::string("Error create message: ") + e.what()); }
		msg = std::move(tmpPtr);
	}
	else{
		HttpVersion v;
		try{ v = parseVersion(parts.at(0)); }
		catch(std::runtime_error &e){ throw std::runtime_error(std::string("Error create message: ") + e.what()); }

		std::unique_ptr<HttpResponse> tmpPtr = std::make_unique<HttpResponse>();
		tmpPtr->version = v;

		try{
			std::size_t pos;
			tmpPtr->statusCode = std::stoi(parts.at(1), &pos);
			if (pos != parts.at(1).size()) return nullptr;
		}
		catch(const std::invalid_argument& err){ return nullptr; }
		catch(const std::out_of_range& err) { return nullptr; }

		if(tmpPtr->statusCode < 100 || tmpPtr->statusCode > 599) return nullptr;
		for(std::size_t i = 2; i < parts.size(); i++)
			tmpPtr->reasonPhrase += parts.at(i) + (i != parts.size() - 1 ? " " : "");
		msg = std::move(tmpPtr);
	}
	return msg;
}
HttpHeader HttpParser::parseHeaders(const std::string& line){
	/*
	 * if there is
	 * User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64)
	 * it becomes to ["Mozilla/5.0","(Windows","NT", "10.0;", "Win64;","x64)"]
	 * that's not right.
	 */
	HttpHeader header;
	std::size_t pos = line.find(':');
	if (pos == std::string::npos)
		throw std::runtime_error("Invalid format");

	header.name = line.substr(0, pos);
	std::istringstream vectorLine(line.substr(pos + 1));
	std::string token;

	while (vectorLine >> token)
		header.value.push_back(token);
	return header;
}
std::string HttpParser::parseBody(std::istream&  line, std::vector<HttpHeader> headers){
	size_t ContentLength = 0;
	size_t headerSize = headers.size();
	for(size_t i = 0; i < headerSize; i++){
		HttpHeader tmp = headers.at(i);
		if(tmp.name != "Content-Length") continue;

		try{
			std::size_t pos;
			ContentLength = stoi(tmp.value.at(0), &pos);
			if (pos != tmp.value.at(0).size()) throw std::runtime_error("Invalid Content-Length format");
		}
		catch(const std::invalid_argument& err){ throw std::runtime_error("Invalid Content-Length format"); }
		catch(const std::out_of_range& err) { throw std::runtime_error("Invalid Content-Length format"); }
	}
	std::string body(ContentLength, '\0');
	if(ContentLength > 0)
		line.read(body.data(), static_cast<std::streamsize>(ContentLength));
	//add check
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
		v.major = std::stoi(majorStr, &pos);
		if (pos != majorStr.size()) throw std::runtime_error(std::string("Invalid version format"));
		if(v.major <= 0) throw std::runtime_error(std::string("Invalid version format. Major version can not be less than or equale zero"));

		pos = 0;
		v.minor = std::stoi(minorStr, &pos);
		if (pos != minorStr.size()) throw std::runtime_error(std::string("Invalid version format"));
		if(v.minor < 0) throw std::runtime_error(std::string("Invalid version format. Minor version can not be less than zero"));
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
std::string HttpParser::getHeader(const std::string& message){
	std::string header;
	std::istringstream tmp(message);
	return getHeader(tmp);
}
std::string HttpParser::getHeader(std::istream& message){
	std::string header;
	std::getline(message, header);
	if(header.empty()) throw std::runtime_error("Empty line");
	//correct this
	if(header.back() == '\r') header.pop_back();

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
