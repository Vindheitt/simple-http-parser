#include <cstddef>
#include <http-parser.h>
#include <iostream>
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
	catch(const std::runtime_error& err){ return nullptr; }

	std::istringstream startLine(header);

	std::vector<std::string> parts;
	std::string token;

	while (startLine >> token)
		parts.push_back(token);

	if(parts.size() < 2) return nullptr;
	HttpMethod m;
	double v;
	if((m = getMethod(parts.at(0))) != HttpMethod::NONE && parts.size() == 3){
		std::unique_ptr<HttpRequest> msg;
		msg = std::make_unique<HttpRequest>();
		msg->method = m;
		msg->uri = parts.at(1);
		msg->protocolVersion = getHttpVersion(parts.at(2));
		if(msg->protocolVersion == -1) return nullptr;
		return msg;
	}
	else if((v = getHttpVersion(parts.at(0))) != -1){
		std::unique_ptr<HttpResponse> msg;
		msg = std::make_unique<HttpResponse>();
		msg->protocolVersion = v;

		try{
			std::size_t pos;
			msg->statusCode = std::stoi(parts.at(1), &pos);
			if (pos != parts.at(1).size()) return nullptr;
		}
		catch(const std::invalid_argument& err){ return nullptr; }
		catch (const std::out_of_range& err) { return nullptr; }

		if(msg->statusCode < 100 || msg->statusCode > 599) return nullptr;
		for(std::size_t i = 2; i < parts.size(); i++){
			msg->reasonPhrase += parts.at(i) + (i != parts.size() - 1 ? " ": "");
		}
		return msg;
	}
	return nullptr;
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
	std::istringstream vectorLine(line.substr(pos+1));
	std::string token;

	while (vectorLine >> token)
		header.value.push_back(token);
	return header;
}
std::string HttpParser::parseBody(std::istream&  line, std::vector<HttpHeader> headers){

	size_t ContentLength = 0;
	for(size_t i = 0; i < headers.size(); i++){
		HttpHeader tmp = headers.at(i);
		if(tmp.name != "Content-Length")
			continue;
		try{
			std::size_t pos;
			ContentLength = stoi(tmp.value.at(0), &pos);
			if (pos != tmp.value.at(0).size()) throw std::runtime_error("err");
		}
		catch(const std::invalid_argument& err){ throw std::runtime_error("err"); }
		catch (const std::out_of_range& err) { throw std::runtime_error("err"); }
	}
	std::string body(ContentLength, '\0');
	if(ContentLength > 0)
		line.read(body.data(), static_cast<std::streamsize>(ContentLength));
	//add check
	return body;
}
double HttpParser::getHttpVersion(const std::string& s){
	std::size_t pos = s.find('/');
	if (pos == std::string::npos)
		return -1;
	std::string proto = s.substr(0, pos);
	if(proto != "HTTP")
		return -1;
	std::string version = s.substr(pos + 1);
	try {
		pos = 0;
		double v = std::stod(version, &pos);
		if(v < 0) return -1;
		if (pos != version.size()) return -1;

		return v;
	}
	catch(const std::invalid_argument& err){ return -1; }
	catch (const std::out_of_range& err) { return -1; }
}
HttpMethod HttpParser::getMethod(const std::string& s){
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
double HttpMessage::getVersion()const{ return protocolVersion; }
const std::vector<HttpHeader>& HttpMessage::getHeaders()const{ return headers; };
const std::string& HttpMessage::getBody() const{ return body; };
int HttpResponse::getStatusCode() const{ return statusCode; };
const std::string& HttpResponse::getReasonPhrase() const{ return reasonPhrase; };
HttpMethod HttpRequest::getMethod() const{ return method; };
const std::string HttpRequest::getStrMethod() const{
	if(this->method == HttpMethod::GET)    return "GET";
	if(this->method == HttpMethod::POST)   return "POST";
	if(this->method == HttpMethod::PUT)    return "PUT";
	if(this->method == HttpMethod::PATCH)  return "PATCH";
	if(this->method == HttpMethod::DELETE) return "DELETE";
	if(this->method == HttpMethod::HEAD)   return "HEAD";

	return "";
}
const std::string& HttpRequest::getUri() const{ return uri; };
//-----------------------------------------
// void HttpIO::getMessage(std::string& msg);
// void HttpIO::getMessage(std::istream& msg);
// void HttpIO::getMessage(std::ifstream& msg);
//
void HttpIO::showMessage(ParseResult& res){

	switch (res.msg->msgType()) {
		case HttpMessageType::Request:
			showTitle(static_cast<HttpRequest&>(*res.msg));
			break;
		case HttpMessageType::Response:
			showTitle(static_cast<HttpResponse&>(*res.msg));
			break;
	}

	for(std::size_t i = 0; i < res.msg->getHeaders().size(); i++){
		std::cout << res.msg->getHeaders().at(i).name << ": ";
		for(std::size_t j = 0; j < res.msg->getHeaders().at(i).value.size(); j++){
			std::cout << res.msg->getHeaders().at(i).value.at(j);
			std::cout << (j != res.msg->getHeaders().at(i).value.size() - 1 ? " ": "");
		}
		std::cout << "\n";
	}
	std::cout << "\n" << res.msg->getBody() << "\n";
}
void HttpIO::showTitle(HttpRequest& msg){
	std::cout << msg.getStrMethod() << " " << msg.getUri() << " " << "HTTP/"<< msg.getVersion()  <<  " " << "\n";
}
void HttpIO::showTitle(HttpResponse& msg){
	std::cout << "HTTP/"<< msg.getVersion() << " " << msg.getStatusCode() << " " << msg.getReasonPhrase() << "\n";
}
