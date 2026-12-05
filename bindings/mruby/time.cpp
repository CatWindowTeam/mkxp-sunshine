//TODO: rewrite it to SDL3 only solution

#include <mruby.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_time.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_platform_defines.h>
#include "logger.h"
#include "binding-utils.h"
#include <ctime>
#include <string>

static SDL_DateTime dt;
static SDL_Time ticks;

static mrb_value get_month(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(dt.month);
}

static mrb_value get_day(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(dt.day);
}

static mrb_value get_hours(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(dt.hour);
}

struct TimeValue{
	SDL_Time ns;
};

static const mrb_data_type TimeType = { "Time", freeInstance<TimeValue> };

mrb_value timeFromSDL(mrb_state *mrb, SDL_Time ns){
	return wrapObject(mrb, new TimeValue{ ns }, TimeType);
}

static SDL_Time getTime(mrb_state *mrb, mrb_value self){
	return getPrivateData<TimeValue>(mrb, self, TimeType)->ns;
}

static SDL_Time currentTime(){
	SDL_Time ns = 0;
	SDL_GetCurrentTime(&ns);
	return ns;
}

static SDL_Time secondsToNs(mrb_state *mrb, mrb_value seconds){
	if (mrb_integer_p(seconds))
		return SDL_SECONDS_TO_NS(mrb_integer(seconds));
	return static_cast<SDL_Time>(mrb_as_float(mrb, seconds) * SDL_NS_PER_SECOND);
}

static struct tm localTime(SDL_Time ns){
	time_t seconds = static_cast<time_t>(ns / SDL_NS_PER_SECOND);
	struct tm result{};
	#ifdef SDL_PLATFORM_WINDOWS
		localtime_s(&result, &seconds);
	#else
		localtime_r(&seconds, &result);
	#endif
	return result;
}

static mrb_value timeInitialize(mrb_state *mrb, mrb_value self){
	setPrivateData(self, new TimeValue{ currentTime() }, TimeType);
	return self;
}

static mrb_value timeNow(mrb_state *mrb, mrb_value self){
	return timeFromSDL(mrb, currentTime());
}

static mrb_value timeAt(mrb_state *mrb, mrb_value self){
	mrb_value seconds;
	mrb_float usec = 0;
	mrb_get_args(mrb, "o|f", &seconds, &usec);
	return timeFromSDL(mrb, secondsToNs(mrb, seconds) + static_cast<SDL_Time>(usec * 1000));
}

static mrb_value timeToI(mrb_state *mrb, mrb_value self){
	return mrb_int_value(mrb, getTime(mrb, self) / SDL_NS_PER_SECOND);
}

static mrb_value timeToF(mrb_state *mrb, mrb_value self){
	return mrb_float_value(mrb, static_cast<mrb_float>(getTime(mrb, self)) / SDL_NS_PER_SECOND);
}

static mrb_value timeCompare(mrb_state *mrb, mrb_value self){
	mrb_value other;
	mrb_get_args(mrb, "o", &other);
	if (!mrb_data_check_get_ptr(mrb, other, &TimeType))
		return mrb_nil_value();
	SDL_Time a = getTime(mrb, self);
	SDL_Time b = getTime(mrb, other);
	return mrb_int_value(mrb, a < b ? -1 : (a > b ? 1 : 0));
}

static mrb_value timePlus(mrb_state *mrb, mrb_value self){
	mrb_value seconds;
	mrb_get_args(mrb, "o", &seconds);
	return timeFromSDL(mrb, getTime(mrb, self) + secondsToNs(mrb, seconds));
}

static mrb_value timeMinus(mrb_state *mrb, mrb_value self){
	mrb_value other;
	mrb_get_args(mrb, "o", &other);
	if (mrb_data_check_get_ptr(mrb, other, &TimeType))
		return mrb_float_value(mrb, static_cast<mrb_float>(getTime(mrb, self) - getTime(mrb, other)) / SDL_NS_PER_SECOND);
	return timeFromSDL(mrb, getTime(mrb, self) - secondsToNs(mrb, other));
}

static std::string formatTime(SDL_Time ns, const char *format){
	struct tm local = localTime(ns);
	std::string out(256, '\0');
	while (true){
		size_t length = std::strftime(&out[0], out.size(), format, &local);
		if (length > 0 || out.size() >= 4096 || format[0] == '\0'){
			out.resize(length);
			return out;
		}
		out.resize(out.size() * 2);
	}
}

static mrb_value timeStrftime(mrb_state *mrb, mrb_value self){
	const char *format;
	mrb_get_args(mrb, "z", &format);
	std::string text = formatTime(getTime(mrb, self), format);
	return mrb_str_new(mrb, text.data(), text.size());
}

static mrb_value timeToS(mrb_state *mrb, mrb_value self){
	std::string text = formatTime(getTime(mrb, self), "%Y-%m-%d %H:%M:%S %z");
	return mrb_str_new(mrb, text.data(), text.size());
}

#define TIME_FIELD(name, expr) \
	static mrb_value time_##name(mrb_state *mrb, mrb_value self){ \
		struct tm local = localTime(getTime(mrb, self)); \
		return mrb_int_value(mrb, expr); \
	}

TIME_FIELD(year, local.tm_year + 1900)
TIME_FIELD(month, local.tm_mon + 1)
TIME_FIELD(day, local.tm_mday)
TIME_FIELD(hour, local.tm_hour)
TIME_FIELD(min, local.tm_min)
TIME_FIELD(sec, local.tm_sec)
TIME_FIELD(wday, local.tm_wday)
TIME_FIELD(yday, local.tm_yday + 1)

static void timeClassInit(mrb_state *mrb){
	struct RClass *klass = defineDataClass(mrb, "Time");
	mrb_include_module(mrb, klass, mrb_module_get(mrb, "Comparable"));
	mrb_define_class_method(mrb, klass, "now", timeNow, MRB_ARGS_NONE());
	mrb_define_class_method(mrb, klass, "at", timeAt, MRB_ARGS_ARG(1, 1));
	mrb_define_method(mrb, klass, "initialize", timeInitialize, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "to_i", timeToI, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "to_f", timeToF, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "<=>", timeCompare, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, klass, "+", timePlus, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, klass, "-", timeMinus, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, klass, "strftime", timeStrftime, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, klass, "to_s", timeToS, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "inspect", timeToS, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "year", time_year, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "month", time_month, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "mon", time_month, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "day", time_day, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "mday", time_day, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "hour", time_hour, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "min", time_min, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "sec", time_sec, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "wday", time_wday, MRB_ARGS_NONE());
	mrb_define_method(mrb, klass, "yday", time_yday, MRB_ARGS_NONE());
}

void TimeBindingInit(mrb_state *mrb){
	timeClassInit(mrb);
	struct RClass *m = mrb_define_module(mrb, "CTime");
	mrb_define_module_function(mrb, m, "month", get_month, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, m, "day", get_day, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, m, "hour", get_hours, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, m, "at", timeAt, MRB_ARGS_ARG(1, 1));
	if (!SDL_GetCurrentTime(&ticks)){
		Log("SDL_GetCurrentTime failed: ", SDL_GetError());
		return;
	}

	if (!SDL_TimeToDateTime(ticks, &dt, true)){
		Log("SDL_TimeToDateTime failed: ", SDL_GetError());
		return;
	}
}
