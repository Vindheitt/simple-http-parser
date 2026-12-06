#include <http-io.h>
#include <http-parser.h>
#include <ios>
#include <iostream>
#include <fstream>
#include <sstream>
#include <memory>

std::unique_ptr<std::istream> HttpIO::openFile(const std::string& path){
	std::unique_ptr<std::istream> file = std::make_unique<std::ifstream>(path, std::ios::binary);
	if(!(*file)){
		throw std::runtime_error("Can not open file: " + path);
	}
 	return file;
}
std::unique_ptr<std::istream> HttpIO::readStdin(){
	std::ostringstream buf;
	buf << std::cin.rdbuf();

	return std::make_unique<std::istringstream>(buf.str());
}
//-----------------------------------------
void HttpIO::showMessage(ParseResult& res){
	if(res.status == ParseStatus::Error){
		std::size_t tmpSize = res.errors.size();
		for(std::size_t i = 0; i < tmpSize; i++)
			std::cerr << res.errors.at(i) << " ";
		return;
	}

	switch (res.msg->msgType()) {
		case HttpMessageType::Request:
			showTitle(static_cast<HttpRequest&>(*res.msg));
			break;
		case HttpMessageType::Response:
			showTitle(static_cast<HttpResponse&>(*res.msg));
			break;
	}
	std::size_t headerSize = res.msg->getHeaders().size();
	for(std::size_t i = 0; i < headerSize; i++){
		std::cout << res.msg->getHeaders().at(i).name << ": ";
		std::size_t tmpSize = res.msg->getHeaders().at(i).value.size();

		for(std::size_t j = 0; j < tmpSize; j++){
			std::cout << res.msg->getHeaders().at(i).value.at(j);
			std::cout << (j != res.msg->getHeaders().at(i).value.size() - 1 ? " ": "");
		}

		std::cout << "\n";
	}
	std::cout << "\n" << res.msg->getBody() << "\n";
}
void HttpIO::showTitle(HttpRequest& msg){
	std::cout << msg.getStrMethod() << " " << msg.getUri() << " " << "HTTP/"<< msg.getVersion()  << "\n";
}
void HttpIO::showTitle(HttpResponse& msg){
	std::cout << "HTTP/"<< msg.getVersion() << " " << msg.getStatusCode() << " " << msg.getReasonPhrase() << "\n";
}
