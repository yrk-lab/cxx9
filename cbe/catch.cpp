// What eh.c needs to know of libc++abi's exceptions.  It is compiled
// with libc++abi, whose src directory has these headers.
#include "cxa_exception.h"
#include "cxa_handlers.h"
#include "private_typeinfo.h"

using namespace __cxxabiv1;

static __cxa_exception *
header(_Unwind_Exception *x)
{
	return reinterpret_cast<__cxa_exception *>(x + 1) - 1;
}

// does a catch of this type take x?  Then its object is what
// __cxa_begin_catch gives.
extern "C" int
__cxx_catches(const __shim_type_info *type, _Unwind_Exception *x)
{
	if(!__isOurExceptionClass(x))
		return type == nullptr;
	auto h = header(x);
	void *obj = h + 1;
	if((__getExceptionClass(x) & 0xff) == 1)
		obj = reinterpret_cast<__cxa_dependent_exception *>(h)->primaryException;
	if(type != nullptr){
		auto thrown = static_cast<const __shim_type_info *>(h->exceptionType);
		if(!type->can_catch(thrown, obj))
			return 0;
	}
	h->adjustedPtr = obj;
	return 1;
}

// objects were destroyed on the way, but nobody catches x
extern "C" void
__cxx_uncaught(_Unwind_Exception *x)
{
	__cxa_begin_catch(x);
	if(__isOurExceptionClass(x))
		std::__terminate(header(x)->terminateHandler);
	std::terminate();
}
