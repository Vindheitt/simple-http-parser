#include <http-io.h>
#include <http-parser.h>
#include <iostream>
#include <memory>
#include <vector>

int HttpOut::showMessage(const ParseResult& res){
	if(res.status == ParseStatus::Error){
		showErr(res);
		return -1;
	}

	switch (res.msg->msgType()) {
		case HttpMessageType::Request:
			showTitle(static_cast<HttpRequest&>(*res.msg));
			break;
		case HttpMessageType::Response:
			showTitle(static_cast<HttpResponse&>(*res.msg));
			break;
	}
	showHeaders(*res.msg);
	std::cout << "\n" << res.msg->getBody() << "\n";
	return 0;
}
void HttpOut::showErr(const ParseResult& res){
	std::cerr << res.errors << "\n";
	std::cerr << "Failed parse!\n";
}
void HttpOut::showHeaders(const HttpMessage& msg){
	std::vector<HttpHeader> tmpVector = msg.getHeaders();
	std::size_t headerSize = tmpVector.size();
	for(std::size_t i = 0; i < headerSize; i++){
		std::cout << tmpVector.at(i).name << ": " << tmpVector.at(i).value << "\n";
	}
//
// 	for(std::size_t i = 0; i < headerSize; i++){
// 		std::cout << tmpVector.at(i).name << ": ";
//
// 		std::size_t tmpSize = tmpVector.at(i).value.size();
// 		for(std::size_t j = 0; j < tmpSize; j++){
// 			std::cout << tmpVector.at(i).value.at(j);
// 			std::cout << (j != tmpSize - 1 ? " " : "\n");
// 		}
// 	}
}
void HttpOut::showTitle(const HttpRequest& msg){
	std::cout << msg.getStrMethod();
	std::cout << " " << msg.getUri() << " ";
	showVersion(msg); std::cout << "\n";
}
void HttpOut::showTitle(const HttpResponse& msg){
	showVersion(msg);
	std::cout << " " << msg.getStatusCode();
	std::cout << " " << msg.getReasonPhrase() << "\n";
}
void HttpOut::showVersion(const HttpMessage& msg){
	HttpVersion v =  msg.getVersion();
	std::cout << "HTTP/"<< static_cast<int>(v.major) << "." << static_cast<int>(v.minor);
}
