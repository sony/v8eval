#include "v8eval.h"

#include <cassert>
#include <cstdlib>
#include <cstring>
#include <memory>

#include "libplatform/libplatform.h"

namespace v8eval {

// A raw pointer rather than a static std::unique_ptr: dispose() may run from
// another static destructor, and the platform must outlive it.
static v8::Platform* platform = nullptr;

void set_flags(const std::string& flags) {
  v8::V8::SetFlagsFromString(flags.c_str(), static_cast<int>(flags.length()));
}

bool initialize() {
  if (platform) {
    return false;
  }

  platform = v8::platform::NewDefaultPlatform().release();
  v8::V8::InitializePlatform(platform);

  return v8::V8::Initialize();
}

bool dispose() {
  if (!platform) {
    return false;
  }

  v8::V8::Dispose();

  v8::V8::DisposePlatform();
  delete platform;
  platform = nullptr;

  return true;
}

_V8::_V8() {
  v8::Isolate::CreateParams create_params;
  allocator_.reset(v8::ArrayBuffer::Allocator::NewDefaultAllocator());
  create_params.array_buffer_allocator = allocator_.get();
  isolate_ = v8::Isolate::New(create_params);

  v8::Locker locker(isolate_);

  v8::Isolate::Scope isolate_scope(isolate_);
  v8::HandleScope handle_scope(isolate_);
  context_.Reset(isolate_, new_context());
}

_V8::~_V8() {
  {
    v8::Locker locker(isolate_);
    context_.Reset();
  }
  isolate_->Dispose();
}

v8::Local<v8::Context> _V8::context() {
  assert(!context_.IsEmpty());
  return context_.Get(isolate_);
}

v8::Local<v8::Context> _V8::new_context(v8::Local<v8::ObjectTemplate> global_tmpl, v8::Local<v8::Value> global_obj) {
  if (global_tmpl.IsEmpty() && global_obj.IsEmpty()) {
    v8::Local<v8::ObjectTemplate> global = v8::ObjectTemplate::New(isolate_);
    return v8::Context::New(isolate_, nullptr, global);
  } else {
    return v8::Context::New(isolate_, nullptr, global_tmpl, global_obj);
  }
}

v8::Local<v8::String> _V8::new_string(const char* str) {
  return v8::String::NewFromUtf8(isolate_, str ? str : "", v8::NewStringType::kNormal).ToLocalChecked();
}

std::string _V8::to_std_string(v8::Local<v8::Value> value) {
  v8::String::Utf8Value str(isolate_, value);
  return *str ? *str : "Error: Cannot convert to string";
}

v8::Local<v8::Value> _V8::json_parse(v8::Local<v8::Context> context, v8::Local<v8::String> str) {
  v8::Local<v8::Object> global = context->Global();
  v8::Local<v8::Object> json = global->Get(context, new_string("JSON")).ToLocalChecked()->ToObject(context).ToLocalChecked();
  v8::Local<v8::Function> parse = json->Get(context, new_string("parse")).ToLocalChecked().As<v8::Function>();

  v8::Local<v8::Value> result;
  v8::Local<v8::Value> value = str;
  if (!parse->Call(context, json, 1, &value).ToLocal(&result)) {
    return v8::Local<v8::Value>();  // empty
  } else {
    return result;
  }
}

v8::Local<v8::String> _V8::json_stringify(v8::Local<v8::Context> context, v8::Local<v8::Value> value) {
  v8::Local<v8::Object> global = context->Global();
  v8::Local<v8::Object> json = global->Get(context, new_string("JSON")).ToLocalChecked()->ToObject(context).ToLocalChecked();
  v8::Local<v8::Function> stringify = json->Get(context, new_string("stringify")).ToLocalChecked().As<v8::Function>();

  v8::Local<v8::Value> result;
  v8::Local<v8::String> str;
  if (!stringify->Call(context, json, 1, &value).ToLocal(&result) || !result->ToString(context).ToLocal(&str)) {
    return new_string("");
  } else {
    return str;
  }
}

std::string _V8::eval(const std::string& src) {
  v8::Locker locker(isolate_);

  v8::Isolate::Scope isolate_scope(isolate_);
  v8::HandleScope handle_scope(isolate_);

  v8::Local<v8::Context> context = this->context();
  v8::Context::Scope context_scope(context);

  v8::TryCatch try_catch(isolate_);

  v8::Local<v8::String> source = new_string(src.c_str());

  v8::Local<v8::String> name = new_string("v8eval");
  v8::ScriptOrigin origin(name);

  v8::Local<v8::Script> script;
  if (!v8::Script::Compile(context, source, &origin).ToLocal(&script)) {
    return to_std_string(try_catch.Exception());
  } else {
    v8::Local<v8::Value> result;
    if (!script->Run(context).ToLocal(&result)) {
      v8::Local<v8::Value> stack;
      if (!try_catch.StackTrace(context).ToLocal(&stack)) {
        return to_std_string(try_catch.Exception());
      } else {
        return to_std_string(stack);
      }
    } else {
      return to_std_string(json_stringify(context, result));
    }
  }
}

std::string _V8::call(const std::string& func, const std::string& args) {
  v8::Locker locker(isolate_);

  v8::Isolate::Scope isolate_scope(isolate_);
  v8::HandleScope handle_scope(isolate_);

  v8::Local<v8::Context> context = this->context();
  v8::Context::Scope context_scope(context);

  v8::TryCatch try_catch(isolate_);

  v8::Local<v8::Object> global = context->Global();
  v8::Local<v8::Value> result;
  if (!global->Get(context, new_string(func.c_str())).ToLocal(&result)) {
    return to_std_string(try_catch.Exception());
  } else if (!result->IsFunction()) {
    return "TypeError: '" + func + "' is not a function";
  }

  v8::Local<v8::Function> function = result.As<v8::Function>();
  v8::Local<v8::Function> apply = function->Get(context, new_string("apply")).ToLocalChecked().As<v8::Function>();
  v8::Local<v8::Value> arguments = json_parse(context, new_string(args.c_str()));
  if (arguments.IsEmpty() || !arguments->IsArray()) {
    return "TypeError: '" + args + "' is not an array";
  }

  v8::Local<v8::Value> values[] = { function, arguments };
  if (!apply->Call(context, function, 2, values).ToLocal(&result)) {
    return to_std_string(try_catch.Exception());
  } else {
    return to_std_string(json_stringify(context, result));
  }
}

// CreateDataProperty defines an own property without running setters that
// script code may have installed on Object.prototype. A failure leaves a
// pending exception, so it is reported to the caller instead of aborting.
static bool set_heap_property(v8::Isolate* isolate, v8::Local<v8::Context> context, v8::Local<v8::Object> obj, const char* name, double value) {
  v8::Local<v8::String> key = v8::String::NewFromUtf8(isolate, name, v8::NewStringType::kNormal).ToLocalChecked();
  return obj->CreateDataProperty(context, key, v8::Number::New(isolate, value)).FromMaybe(false);
}

void Heap(const v8::FunctionCallbackInfo<v8::Value>& args) {
  v8::Isolate* isolate = args.GetIsolate();
  v8::Local<v8::Context> context = isolate->GetCurrentContext();

  v8::HeapStatistics s;
  isolate->GetHeapStatistics(&s);

  v8::Local<v8::Object> obj = v8::Object::New(isolate);
  if (!set_heap_property(isolate, context, obj, "totalHeapSize", s.total_heap_size()) ||
      !set_heap_property(isolate, context, obj, "totalHeapSizeExecutable", s.total_heap_size_executable()) ||
      !set_heap_property(isolate, context, obj, "totalPhysicalSize", s.total_physical_size()) ||
      !set_heap_property(isolate, context, obj, "totalAvailableSize", s.total_available_size()) ||
      !set_heap_property(isolate, context, obj, "usedHeapSize", s.used_heap_size()) ||
      !set_heap_property(isolate, context, obj, "heapSizeLimit", s.heap_size_limit()) ||
      !set_heap_property(isolate, context, obj, "mallocedMemory", s.malloced_memory()) ||
      !set_heap_property(isolate, context, obj, "peakMallocedMemory", s.peak_malloced_memory()) ||
      !set_heap_property(isolate, context, obj, "doesZapGarbage", s.does_zap_garbage())) {
    return;
  }

  args.GetReturnValue().Set(obj);
}

void _V8::enable_heap_report() {
  v8::Locker locker(isolate_);

  v8::Isolate::Scope isolate_scope(isolate_);
  v8::HandleScope handle_scope(isolate_);

  v8::Local<v8::Context> context = this->context();
  v8::Context::Scope context_scope(context);

  v8::Local<v8::Function> heap = v8::FunctionTemplate::New(isolate_, Heap)->GetFunction(context).ToLocalChecked();
  context->Global()->Set(context, new_string("heap"), heap).Check();
}

}  // namespace v8eval
