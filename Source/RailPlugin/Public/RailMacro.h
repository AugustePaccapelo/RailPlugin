// Fill out your copyright notice in the Description page of Project Settings.


#pragma once

#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogRailPlugin, Log, All)
inline DEFINE_LOG_CATEGORY(LogRailPlugin);

#define RP_PRINT_ERRORS
#define RP_PRINT_WARNINGS
#define RP_PRINT_INFOS

// ----- Logs ----- \\

#define RP_LOG(Type, Message, ...) UE_LOG(LogRailPlugin, Type, TEXT("[%s:%d] ") Message, TEXT(__FILE__), __LINE__ __VA_OPT__(,) __VA_ARGS__);

#ifdef RP_PRINT_ERRORS
	#define RP_LOG_ERROR_IMPLEMENTATION(Message, bPrint, ...) \
		if (bPrint) \
		{ \
			RP_LOG(Error, Message __VA_OPT__(,) __VA_ARGS__); \
		} 

	#define RP_LOG_ERROR(Message, ...) RP_LOG_ERROR_IMPLEMENTATION(Message, true __VA_OPT__(,) __VA_ARGS__)
	#define RP_LOG_ERROR_COND(Message, bPrint, ...) RP_LOG_ERROR_IMPLEMENTATION(Message, bPrint __VA_OPT__(,) __VA_ARGS__)
#else
	#define RP_LOG_ERROR_IMPLEMENTATION(Message, bPrint, ...)
	#define RP_LOG_ERROR(Message, ...)
	#define RP_LOG_ERROR_COND(Message, bPrint, ...)
#endif

#ifdef RP_PRINT_WARNINGS
	#define RP_LOG_WARNING_IMPLEMENTATION(Message, bPrint, ...) \
		if (bPrint) \
		{ \
			RP_LOG(Warning, Message __VA_OPT__(,) __VA_ARGS__); \
		} 

	#define RP_LOG_WARNING(Message, ...) RP_LOG_WARNING_IMPLEMENTATION(Message, true __VA_OPT__(,) __VA_ARGS__)
	#define RP_LOG_WARNING_COND(Message, bPrint, ...) RP_LOG_WARNING_IMPLEMENTATION(Message, bPrint __VA_OPT__(,) __VA_ARGS__)
#else
	#define RP_LOG_WARNING_IMPLEMENTATION(Message, bPrint, ...)
	#define RP_LOG_WARNING(Message, ...)
	#define RP_LOG_WARNING_COND(Message, bPrint, ...)
#endif

#ifdef RP_PRINT_INFOS
	#define RP_LOG_INFO_IMPLEMENTATION(Message, bPrint, ...) \
		if (bPrint) \
		{ \
			RP_LOG(Log, Message __VA_OPT__(,) __VA_ARGS__); \
		} 

	#define RP_LOG_INFO(Message, ...) RP_LOG_INFO_IMPLEMENTATION(Message, true __VA_OPT__(,) __VA_ARGS__)
	#define RP_LOG_INFO_COND(Message, bPrint, ...) RP_LOG_INFO_IMPLEMENTATION(Message, bPrint __VA_OPT__(,) __VA_ARGS__)
#else
	#define RP_LOG_INFO_IMPLEMENTATION(Message, bPrint, ...)
	#define RP_LOG_INFO(Message, ...)
	#define RP_LOG_INFO_COND(Message, bPrint, ...)
#endif

// ----- Pointers checks ----- \\

// ----- Cpp pointers

#define RP_CHECK_PTR(Pointer, ...) if (!Pointer) {return __VA_ARGS__;}

#define RP_CHECK_PTR_LOG(Pointer, ...)  if (!Pointer) { \
		RP_LOG_ERROR(TEXT(#Pointer)); \
		return __VA_ARGS__; \
	}

#define RP_CHECK_PTR_LOG_COND(Pointer, bPrint, ...)if (!Pointer) { \
		RP_LOG_ERROR_COND(TEXT(#Pointer), bPrint); \
		return __VA_ARGS__; \
	}

// ----- UObjects pointers

#define RP_CHECK_PTR_UOBJECT(Pointer, ...) if (!IsValid(Pointer)) {return __VA_ARGS__;}

#define RP_CHECK_PTR_UOBJECT_LOG(Pointer, ...)  if (!IsValid(Pointer)) { \
		RP_LOG_ERROR(TEXT(#Pointer)); \
		return __VA_ARGS__; \
	}

#define RP_CHECK_PTR_UOBJECT_LOG_COND(Pointer, bPrint, ...)if (!IsValid(Pointer)) { \
		RP_LOG_ERROR_COND(TEXT(#Pointer), bPrint); \
		return __VA_ARGS__; \
	}

// ----- Specific checks

#define RP_CHECK_WORLD(...) RP_CHECK_PTR_LOG(GetWorld(), __VA_ARGS__)