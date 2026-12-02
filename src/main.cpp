#include <iostream>

int main(int argc, char* argv[]){
	if(argc != 2){
		std::cout << "usage: ./http-parser <file>\n";
		return -1;
	}
	std::cout << "There will be code here!\n";
	return 0;
}
