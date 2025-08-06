

#ifndef MY_ERROR_H_
#define MY_ERROR_H_

#include <list>
#include "nlohmann/json.hpp"
#include <exception>

using nlohmann::json;
using std::string;

namespace JsonErrorName 
{

	enum class ErrorCode
	{
		OtherError = 0,
		ParseError = 1,
		KeyError,
		ValueTypeError,
		ValueRangeError,
		RuntimeError
	};

	class JsonError
	{
	public:
		JsonError(ErrorCode code, std::string str) :_code(code), _str(str) {};
		
		~JsonError() = default;

		ErrorCode _code;
		std::string _str; 

	};
}







#endif // !MY_ERROR_H_
