#include <cstddef>
#include <http-parser.h>
#include <istream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

MessageType HttpRequest::msgType()  const { return MessageType::Request;  }
MessageType HttpResponse::msgType() const { return MessageType::Response; }

ParseResult HttpParser::parse(std::istream& message){
	ParseResult result;
	result.msg = createMessage(message);
	if(result.msg == nullptr)
		return result;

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
	if((m = getMethod(parts.at(0))) != HttpMethod::NONE && parts.size() == 3){
		std::unique_ptr<HttpRequest> msg;
		msg = std::make_unique<HttpRequest>();
		msg->method = m;
		msg->uri = parts.at(1);
		msg->protocolVersion = getHttpVersion(parts.at(2));
		if(msg->protocolVersion == -1) return nullptr;
		return msg;
	}
	else if(double v = getHttpVersion(parts.at(0)) != -1){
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
std::string HttpParser::getHeader(std::string& message){
	std::string header;
	std::istringstream tmp(message);
	return getHeader(tmp);
}
std::string HttpParser::getHeader(std::istream& message){
	std::string header;
	std::getline(message, header);
	if(header.empty()) throw std::runtime_error("Incorrect HTTP");

	if(header.back() == '\r') header.pop_back();

	return header;
}
