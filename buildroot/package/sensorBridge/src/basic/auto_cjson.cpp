/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_cjson.cpp
创建作者:
创建日期:2021/11/2
文件功能:
文件版本:v1.0
****************************************************************/
#include <math.h>
#include <string.h>
#include "basic/auto_cjson.h"
#include "basic/auto_free.h"
#include "basic/auto_file.h"
#include "basic/auto_exception.h"
#include "basic/auto_print.h"

#undef TAG
#define TAG "JsonObject:"

JsonObject::JsonObject()
    : m_json_data(nullptr), m_ext_json_data_ref(nullptr), m_key_travers(nullptr) {

}

JsonObject::JsonObject(Cjson* json_data)
    : m_json_data(nullptr), m_ext_json_data_ref(json_data), m_key_travers(json_data) {

}

JsonObject::JsonObject(const std::string& json_str)
    : m_json_data(nullptr), m_ext_json_data_ref(nullptr), m_key_travers(nullptr) {
    Parse(json_str);
}

JsonObject::JsonObject(const JsonObject* json_object)
    : m_json_data(nullptr), m_ext_json_data_ref(nullptr), m_key_travers(nullptr) {
    if (json_object) {
        Parse(json_object->ToString());
    }
}

JsonObject::JsonObject(const JsonObject& json_object)
    : m_json_data(nullptr), m_ext_json_data_ref(nullptr), m_key_travers(nullptr) {
    Parse(json_object.ToString());
}

JsonObject::~JsonObject() {
    Clear();
}

JsonObject& JsonObject::operator=(const JsonObject& json_object) {
    Parse(json_object.ToString().c_str());
    return (*this);
}

bool JsonObject::operator==(const JsonObject& json_object) const {
    return (this->ToString() == json_object.ToString());
}

std::string JsonObject::Minify(const std::string& str_json) {
    s8* json = new s8[str_json.size() + 1];
    memcpy(json, str_json.c_str(), str_json.size());
    json[str_json.size()] = 0;
    AutoFree auto_free([=] { delete[] json; });
    s8* anchor = json;
    s8* into = json;
    while (*json) {
        if (*json == ' ') json++;
        else if (*json == '\t') json++;	/* Whitespace characters. */
        else if (*json == '\r') json++;
        else if (*json == '\n') json++;
        else if (*json == '/' && json[1] == '/')  while (*json && *json != '\n') json++;	/* double-slash comments, to end of line. */
        else if (*json == '/' && json[1] == '*') { while (*json && !(*json == '*' && json[1] == '/')) json++; json += 2; }	/* multiline comments. */
        else if (*json == '\"') { *into++ = *json++; while (*json && *json != '\"') { if (*json == '\\') *into++ = *json++; *into++ = *json++; }*into++ = *json++; } /* string literals, which are \" sensitive. */
        else *into++ = *json++;			/* All other characters. */
    }
    *into = 0;	/* and null-terminate. */
    return std::string(anchor);
}

bool JsonObject::AddEmptySubObject(const std::string& str_key) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateObject();
    if (json_struct == nullptr) {
        m_str_err_msg = std::string("create sub empty object error!");
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::AddEmptySubArray(const std::string& str_key) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateArray();
    if (json_struct == nullptr) {
        m_str_err_msg = std::string("create sub empty array error!");
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::GetKey(std::string& str_key) {
    if (IsArray()) {
        return false;
    }
    if (m_key_travers == nullptr) {
        if (m_json_data != nullptr) {
            m_key_travers = m_json_data;
        }
        else if (m_ext_json_data_ref != nullptr) {
            m_key_travers = m_ext_json_data_ref;
        }
        return false;
    }
    else if (m_key_travers == m_json_data || m_key_travers == m_ext_json_data_ref) {
        Cjson* c = m_key_travers->child;
        if (c) {
            str_key = c->string;
            m_key_travers = c->next;
            return true;
        }
        else {
            return false;
        }
    }
    else {
        str_key = m_key_travers->string;
        m_key_travers = m_key_travers->next;
        return true;
    }
}

void JsonObject::ResetTraversing() {
    if (m_json_data != nullptr) {
        m_key_travers = m_json_data;
    }
    else {
        m_key_travers = m_ext_json_data_ref;
    }
}

JsonObject& JsonObject::operator[](const std::string& str_key) {
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter == m_map_json_object_ref.end()) {
        Cjson* json_struct = nullptr;
        if (m_json_data != nullptr) {
            if (m_json_data->type == cJSON_Object) {
                json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
            }
        }
        else if (m_ext_json_data_ref != nullptr) {
            if (m_ext_json_data_ref->type == cJSON_Object) {
                json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
            }
        }
        if (json_struct == nullptr) {
            JsonObject* json_object = new JsonObject();
            m_map_json_object_ref.insert(std::pair<std::string, JsonObject*>(str_key, json_object));
            return (*json_object);
        }
        else {
            JsonObject* json_object = new JsonObject(json_struct);
            m_map_json_object_ref.insert(std::pair<std::string, JsonObject*>(str_key, json_object));
            return (*json_object);
        }
    }
    else {
        return (*(iter->second));
    }
}

JsonObject& JsonObject::operator[](u32 which) {
    auto iter = m_map_json_array_ref.find(which);
    if (iter == m_map_json_array_ref.end()) {
        Cjson* json_array = nullptr;
        if (m_json_data != nullptr) {
            if (m_json_data->type == cJSON_Array) {
                json_array = cJSON_GetArrayItem(m_json_data, which);
            }
        }
        else if (m_ext_json_data_ref != nullptr) {
            if (m_ext_json_data_ref->type == cJSON_Array) {
                json_array = cJSON_GetArrayItem(m_ext_json_data_ref, which);
            }
        }
        if (json_array == nullptr) {
            JsonObject* json_object = new JsonObject();
            m_map_json_array_ref.insert(std::pair<u32, JsonObject*>(which, json_object));
            return (*json_object);
        }
        else {
            JsonObject* json_object = new JsonObject(json_array);
            m_map_json_array_ref.insert(std::pair<u32, JsonObject*>(which, json_object));
            return (*json_object);
        }
    }
    else {
        return (*(iter->second));
    }
}

std::string JsonObject::operator()(const std::string& str_key) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return (std::string(""));
    }
    if (json_struct->type == cJSON_String) {
        return (json_struct->valuestring);
    }
    else if (json_struct->type == cJSON_Int) {
        s8 number[128] = { 0 };
        if (json_struct->sign == -1) {
            if (json_struct->valueint <= (s64)MAX_INT32 && (s64)json_struct->valueint >= (s64)MIN_INT32) {
                snprintf(number, sizeof(number), "%d", (s32)json_struct->valueint);
            }
            else {
                snprintf(number, sizeof(number), "%lld", (s64)json_struct->valueint);
            }
        }
        else {
            if ((u64)json_struct->valueint <= (u64)MAX_UINT32) {
                snprintf(number, sizeof(number), "%u", (u32)json_struct->valueint);
            }
            else {
                snprintf(number, sizeof(number), "%llu", json_struct->valueint);
            }
        }
        return (std::string(number));
    }
    else if (json_struct->type == cJSON_Double) {
        char szNumber[128] = { 0 };
        if (fabs(json_struct->valuedouble) < 1.0e-6 || fabs(json_struct->valuedouble) > 1.0e9) {
            snprintf(szNumber, sizeof(szNumber), "%e", json_struct->valuedouble);
        }
        else {
            snprintf(szNumber, sizeof(szNumber), "%f", json_struct->valuedouble);
        }
    }
    else if (json_struct->type == cJSON_False) {
        return (std::string("false"));
    }
    else if (json_struct->type == cJSON_True) {
        return (std::string("true"));
    }
    return (std::string(""));
}

std::string JsonObject::operator()(u32 uiWhich) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, uiWhich);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, uiWhich);
        }
    }
    if (json_struct == nullptr) {
        return (std::string(""));
    }
    if (json_struct->type == cJSON_String) {
        return (json_struct->valuestring);
    }
    else if (json_struct->type == cJSON_Int) {
        char szNumber[128] = { 0 };
        if (json_struct->sign == -1) {
            if (json_struct->valueint <= (s64)MAX_INT32 && (s64)json_struct->valueint >= (s64)MIN_INT32) {
                snprintf(szNumber, sizeof(szNumber), "%d", (s32)json_struct->valueint);
            }
            else {
                snprintf(szNumber, sizeof(szNumber), "%lld", (s64)json_struct->valueint);
            }
        }
        else {
            if ((u64)json_struct->valueint <= (u64)MAX_UINT32) {
                snprintf(szNumber, sizeof(szNumber), "%u", (u32)json_struct->valueint);
            }
            else {
                snprintf(szNumber, sizeof(szNumber), "%llu", json_struct->valueint);
            }
        }
        return (std::string(szNumber));
    }
    else if (json_struct->type == cJSON_Double) {
        char szNumber[128] = { 0 };
        if (fabs(json_struct->valuedouble) < 1.0e-6 || fabs(json_struct->valuedouble) > 1.0e9) {
            snprintf(szNumber, sizeof(szNumber), "%e", json_struct->valuedouble);
        }
        else {
            snprintf(szNumber, sizeof(szNumber), "%f", json_struct->valuedouble);
        }
    }
    else if (json_struct->type == cJSON_False) {
        return (std::string("false"));
    }
    else if (json_struct->type == cJSON_True) {
        return (std::string("true"));
    }
    return (std::string(""));
}

bool JsonObject::Parse(const std::string& str_json) {
    Clear();
    m_json_data = cJSON_Parse(str_json.c_str());
    m_key_travers = m_json_data;
    if (m_json_data == nullptr) {
        m_str_err_msg = std::string("prase json string error at ") + cJSON_GetErrorPtr();
        return false;
    }
    return true;
}

void JsonObject::Clear() {
    m_ext_json_data_ref = nullptr;
    m_key_travers = nullptr;
    if (m_json_data != nullptr) {
        cJSON_Delete(m_json_data);
        m_json_data = nullptr;
    }
    for (auto iter = m_map_json_array_ref.begin(); iter != m_map_json_array_ref.end(); ++iter) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
    }
    m_map_json_array_ref.clear();
    for (auto iter = m_map_json_object_ref.begin(); iter != m_map_json_object_ref.end(); ++iter) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
    }
    m_map_json_object_ref.clear();
}

bool JsonObject::IsEmpty() const {
    if (m_json_data != nullptr) {
        return false;
    }
    else if (m_ext_json_data_ref != nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::IsArray() const {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }

    if (focus_data == nullptr) {
        return false;
    }

    if (focus_data->type == cJSON_Array) {
        return true;
    }
    else {
        return false;
    }
}

std::string JsonObject::ToString() const {
    s8* json_string = nullptr;
    std::string str_json_data = "";
    if (m_json_data != nullptr) {
        json_string = cJSON_PrintUnformatted(m_json_data);
    }
    else if (m_ext_json_data_ref != nullptr) {
        json_string = cJSON_PrintUnformatted(m_ext_json_data_ref);
    }
    if (json_string != nullptr) {
        str_json_data = json_string;
        free(json_string);
    }
    return (str_json_data);
}

std::string JsonObject::ToFormattedString() const {
    s8* json_string = nullptr;
    std::string str_json_data = "";
    if (m_json_data != nullptr) {
        json_string = cJSON_Print(m_json_data);
    }
    else if (m_ext_json_data_ref != nullptr) {
        json_string = cJSON_Print(m_ext_json_data_ref);
    }
    if (json_string != nullptr) {
        str_json_data = json_string;
        free(json_string);
    }
    return (str_json_data);
}

const std::string& JsonObject::GetErrMsg() const {
    return(m_str_err_msg);
}


bool JsonObject::Get(const std::string& str_key, JsonObject& json_object) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    s8* json_string = cJSON_Print(json_struct);
    std::string str_json_data = json_string;
    free(json_string);
    if (json_object.Parse(str_json_data)) {
        return true;
    }
    else {
        return false;
    }
}

bool JsonObject::Get(const std::string& str_key, std::string& str_value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type != cJSON_String) {
        return false;
    }
    str_value = json_struct->valuestring;
    return true;
}

bool JsonObject::Get(const std::string& str_key, s32& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Int) {
        value = (s32)(json_struct->valueint);
        return true;
    }
    else if (json_struct->type == cJSON_Double) {
        value = (s32)(json_struct->valuedouble);
        return true;
    }
    return false;
}

bool JsonObject::Get(const std::string& str_key, u32& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Int) {
        value = (u32)(json_struct->valueint);
        return true;
    }
    else if (json_struct->type == cJSON_Double) {
        value = (u32)(json_struct->valuedouble);
        return true;
    }
    return false;
}

bool JsonObject::Get(const std::string& str_key, s64& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Int) {
        value = (s64)(json_struct->valueint);
        return true;
    }
    else if (json_struct->type == cJSON_Double) {
        value = (s64)(json_struct->valuedouble);
        return true;
    }
    return false;
}

bool JsonObject::Get(const std::string& str_key, u64& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Int) {
        value = (u64)(json_struct->valueint);
        return true;
    }
    else if (json_struct->type == cJSON_Double) {
        value = (u64)(json_struct->valuedouble);
        return true;
    }
    return false;
}

bool JsonObject::Get(const std::string& str_key, bool& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type > cJSON_True) {
        return false;
    }
    value = json_struct->type;
    return true;
}

bool JsonObject::Get(const std::string& str_key, f32& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Double || json_struct->type == cJSON_Int) {
        value = (f32)(json_struct->valuedouble);
        return true;
    }
    return false;
}

bool JsonObject::Get(const std::string& str_key, f64& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Double || json_struct->type == cJSON_Int) {
        value = json_struct->valuedouble;
        return true;
    }
    return false;
}

s32 JsonObject::GetValueType(const std::string& str_key) const {
    cJSON* json_object = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_object = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_object = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_object == nullptr) {
        return -1;
    }
    return (json_object->type);
}

bool JsonObject::IsNull(const std::string& str_key) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_json_data, str_key.c_str());
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Object) {
            json_struct = cJSON_GetObjectItem(m_ext_json_data_ref, str_key.c_str());
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type != cJSON_NULL) {
        return false;
    }
    return true;
}

bool JsonObject::Add(const std::string& str_key, const JsonObject& json_object) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_Parse(json_object.ToString().c_str());
    if (json_struct == nullptr) {
        m_str_err_msg = std::string("prase json string error at ") + cJSON_GetErrorPtr();
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::Add(const std::string& str_key, const std::string& str_value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateString(str_value.c_str());
    if (json_struct == nullptr) {
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::Add(const std::string& str_key, s32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::Add(const std::string& str_key, u32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, 1);
    if (json_struct == nullptr) {
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::Add(const std::string& str_key, s64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::Add(const std::string& str_key, u64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt(value, 1);
    if (json_struct == nullptr) {
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::Add(const std::string& str_key, bool value, bool value_again) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateBool(value);
    if (json_struct == nullptr) {
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::Add(const std::string& str_key, f32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateDouble((f64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::Add(const std::string& str_key, f64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateDouble((f64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::AddNull(const std::string& str_key) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateObject();
        m_key_travers = m_json_data;
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) != nullptr) {
        m_str_err_msg = "key exists!";
        return false;
    }
    Cjson* json_struct = cJSON_CreateNull();
    if (json_struct == nullptr) {
        return false;
    }
    cJSON_AddItemToObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::Delete(const std::string& str_key) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    cJSON_DeleteItemFromObject(focus_data, str_key.c_str());
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    m_key_travers = focus_data;
    return true;
}

bool JsonObject::Replace(const std::string& str_key, const JsonObject& json_object) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    Cjson* json_struct = cJSON_Parse(json_object.ToString().c_str());
    if (json_struct == nullptr) {
        m_str_err_msg = std::string("prase json string error at ") + cJSON_GetErrorPtr();
        return false;
    }
    cJSON_ReplaceItemInObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    return true;
}

bool JsonObject::Replace(const std::string& str_key, const std::string& str_value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateString(str_value.c_str());
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    cJSON_ReplaceItemInObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(const std::string& str_key, s32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    cJSON_ReplaceItemInObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(const std::string& str_key, u32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, 1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    cJSON_ReplaceItemInObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(const std::string& str_key, s64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    cJSON_ReplaceItemInObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(const std::string& str_key, u64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, 1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    cJSON_ReplaceItemInObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(const std::string& str_key, bool value, bool value_again) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateBool(value);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    cJSON_ReplaceItemInObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(const std::string& str_key, f32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateDouble((f64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    cJSON_ReplaceItemInObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(const std::string& str_key, f64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateDouble((f64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    cJSON_ReplaceItemInObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::ReplaceWithNull(const std::string& str_key) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Object) {
        m_str_err_msg = "not a json object! json array?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateNull();
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_object_ref.find(str_key);
    if (iter != m_map_json_object_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_object_ref.erase(iter);
    }
    cJSON_ReplaceItemInObject(focus_data, str_key.c_str(), json_struct);
    if (cJSON_GetObjectItem(focus_data, str_key.c_str()) == nullptr) {
        return false;
    }
    return true;
}

s32 JsonObject::GetArraySize() {
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            return (cJSON_GetArraySize(m_json_data));
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            return (cJSON_GetArraySize(m_ext_json_data_ref));
        }
    }
    return (0);
}

bool JsonObject::Get(s32 which, JsonObject& json_object) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, which);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, which);
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    s8* json_string = cJSON_Print(json_struct);
    std::string str_json_data = json_string;
    free(json_string);
    if (json_object.Parse(str_json_data)) {
        return true;
    }
    else {
        return false;
    }
}

bool JsonObject::Get(s32 which, std::string& str_value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, which);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, which);
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type != cJSON_String) {
        return false;
    }
    str_value = json_struct->valuestring;
    return true;
}

bool JsonObject::Get(s32 which, s32& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, which);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, which);
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Int) {
        value = (s32)(json_struct->valueint);
        return true;
    }
    else if (json_struct->type == cJSON_Double) {
        value = (s32)(json_struct->valuedouble);
        return true;
    }
    return false;
}

bool JsonObject::Get(s32 which, u32& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, which);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, which);
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Int) {
        value = (u32)(json_struct->valueint);
        return true;
    }
    else if (json_struct->type == cJSON_Double) {
        value = (u32)(json_struct->valuedouble);
        return true;
    }
    return false;
}

bool JsonObject::Get(s32 which, s64& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, which);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, which);
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Int) {
        value = (s64)(json_struct->valueint);
        return true;
    }
    else if (json_struct->type == cJSON_Double) {
        value = (s64)(json_struct->valuedouble);
        return true;
    }
    return false;
}

bool JsonObject::Get(s32 which, u64& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, which);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, which);
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Int) {
        value = (u64)(json_struct->valueint);
        return true;
    }
    else if (json_struct->type == cJSON_Double) {
        value = (u64)(json_struct->valuedouble);
        return true;
    }
    return false;
}

bool JsonObject::Get(s32 which, bool& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, which);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, which);
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type > cJSON_True) {
        return false;
    }
    value = json_struct->type;
    return true;
}

bool JsonObject::Get(s32 which, f32& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, which);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, which);
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Double || json_struct->type == cJSON_Int) {
        value = (f32)(json_struct->valuedouble);
        return true;
    }
    return false;
}

bool JsonObject::Get(s32 which, f64& value) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, which);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, which);
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type == cJSON_Double || json_struct->type == cJSON_Int) {
        value = json_struct->valuedouble;
        return true;
    }
    return false;
}

bool JsonObject::IsNull(s32 which) const {
    Cjson* json_struct = nullptr;
    if (m_json_data != nullptr) {
        if (m_json_data->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_json_data, which);
        }
    }
    else if (m_ext_json_data_ref != nullptr) {
        if (m_ext_json_data_ref->type == cJSON_Array) {
            json_struct = cJSON_GetArrayItem(m_ext_json_data_ref, which);
        }
    }
    if (json_struct == nullptr) {
        return false;
    }
    if (json_struct->type != cJSON_NULL) {
        return false;
    }
    return true;
}

bool JsonObject::Add(const JsonObject& json_object) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_Parse(json_object.ToString().c_str());
    if (json_struct == nullptr) {
        m_str_err_msg = std::string("prase json string error at ") + cJSON_GetErrorPtr();
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArray(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    u32 uiLastIndex = (u32)cJSON_GetArraySize(focus_data) - 1;
    for (auto iter = m_map_json_array_ref.begin(); iter != m_map_json_array_ref.end(); ) {
        if (iter->first >= uiLastIndex) {
            if (iter->second != nullptr) {
                delete (iter->second);
                iter->second = nullptr;
            }
            m_map_json_array_ref.erase(iter++);
        }
        else {
            iter++;
        }
    }
    return true;
}

bool JsonObject::Add(const std::string& str_value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateString(str_value.c_str());
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArray(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::Add(s32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArray(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::Add(u32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, 1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArray(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::Add(s64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArray(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::Add(u64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, 1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArray(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::Add(s32 iAnywhere, bool value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateBool(value);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArray(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::Add(f32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateDouble((f64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArray(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::Add(f64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateDouble((f64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArray(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::AddNull() {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateNull();
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArray(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::AddAsFirst(const JsonObject& json_object) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_Parse(json_object.ToString().c_str());
    if (json_struct == nullptr) {
        m_str_err_msg = std::string("prase json string error at ") + cJSON_GetErrorPtr();
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArrayHead(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    for (auto iter = m_map_json_array_ref.begin(); iter != m_map_json_array_ref.end(); ) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter++);
    }
    return true;
}

bool JsonObject::AddAsFirst(const std::string& str_value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateString(str_value.c_str());
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArrayHead(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::AddAsFirst(s32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArrayHead(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::AddAsFirst(u32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArrayHead(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::AddAsFirst(s64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArrayHead(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::AddAsFirst(u64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArrayHead(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::AddAsFirst(s32 iAnywhere, bool value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateBool(value);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArrayHead(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::AddAsFirst(f32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateDouble((f64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArrayHead(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::AddAsFirst(f64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateDouble((f64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArrayHead(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::AddNullAsFirst() {
    Cjson* focus_data = nullptr;
    if (m_json_data != nullptr) {
        focus_data = m_json_data;
    }
    else if (m_ext_json_data_ref != nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        m_json_data = cJSON_CreateArray();
        focus_data = m_json_data;
    }

    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateNull();
    if (json_struct == nullptr) {
        return false;
    }
    s32 iArraySizeBeforeAdd = cJSON_GetArraySize(focus_data);
    cJSON_AddItemToArrayHead(focus_data, json_struct);
    s32 iArraySizeAfterAdd = cJSON_GetArraySize(focus_data);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd) {
        return false;
    }
    return true;
}

bool JsonObject::Delete(s32 which) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    cJSON_DeleteItemFromArray(focus_data, which);
    for (auto iter = m_map_json_array_ref.begin(); iter != m_map_json_array_ref.end(); ) {
        if (iter->first >= (u32)which) {
            if (iter->second != nullptr) {
                delete (iter->second);
                iter->second = nullptr;
            }
            m_map_json_array_ref.erase(iter++);
        }
        else {
            iter++;
        }
    }
    return true;
}

bool JsonObject::Replace(s32 which, const JsonObject& json_object) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_Parse(json_object.ToString().c_str());
    if (json_struct == nullptr) {
        m_str_err_msg = std::string("prase json string error at ") + cJSON_GetErrorPtr();
        return false;
    }
    cJSON_ReplaceItemInArray(focus_data, which, json_struct);
    if (cJSON_GetArrayItem(focus_data, which) == nullptr) {
        return false;
    }
    auto iter = m_map_json_array_ref.find(which);
    if (iter != m_map_json_array_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter);
    }
    return true;
}

bool JsonObject::Replace(s32 which, const std::string& str_value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateString(str_value.c_str());
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_array_ref.find(which);
    if (iter != m_map_json_array_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter);
    }
    cJSON_ReplaceItemInArray(focus_data, which, json_struct);
    if (cJSON_GetArrayItem(focus_data, which) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(s32 which, s32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_array_ref.find(which);
    if (iter != m_map_json_array_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter);
    }
    cJSON_ReplaceItemInArray(focus_data, which, json_struct);
    if (cJSON_GetArrayItem(focus_data, which) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(s32 which, u32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, 1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_array_ref.find(which);
    if (iter != m_map_json_array_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter);
    }
    cJSON_ReplaceItemInArray(focus_data, which, json_struct);
    if (cJSON_GetArrayItem(focus_data, which) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(s32 which, s64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)((u64)value), -1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_array_ref.find(which);
    if (iter != m_map_json_array_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter);
    }
    cJSON_ReplaceItemInArray(focus_data, which, json_struct);
    if (cJSON_GetArrayItem(focus_data, which) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(s32 which, u64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateInt((u64)value, 1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_array_ref.find(which);
    if (iter != m_map_json_array_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter);
    }
    cJSON_ReplaceItemInArray(focus_data, which, json_struct);
    if (cJSON_GetArrayItem(focus_data, which) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(s32 which, bool value, bool bValueAgain) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateBool(value);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_array_ref.find(which);
    if (iter != m_map_json_array_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter);
    }
    cJSON_ReplaceItemInArray(focus_data, which, json_struct);
    if (cJSON_GetArrayItem(focus_data, which) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(s32 which, f32 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateDouble((f64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_array_ref.find(which);
    if (iter != m_map_json_array_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter);
    }
    cJSON_ReplaceItemInArray(focus_data, which, json_struct);
    if (cJSON_GetArrayItem(focus_data, which) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::Replace(s32 which, f64 value) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateDouble((f64)value, -1);
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_array_ref.find(which);
    if (iter != m_map_json_array_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter);
    }
    cJSON_ReplaceItemInArray(focus_data, which, json_struct);
    if (cJSON_GetArrayItem(focus_data, which) == nullptr) {
        return false;
    }
    return true;
}

bool JsonObject::ReplaceWithNull(s32 which) {
    Cjson* focus_data = nullptr;
    if (m_json_data == nullptr) {
        focus_data = m_ext_json_data_ref;
    }
    else {
        focus_data = m_json_data;
    }
    if (focus_data == nullptr) {
        m_str_err_msg = "json data is null!";
        return false;
    }
    if (focus_data->type != cJSON_Array) {
        m_str_err_msg = "not a json array! json object?";
        return false;
    }
    Cjson* json_struct = cJSON_CreateNull();
    if (json_struct == nullptr) {
        return false;
    }
    auto iter = m_map_json_array_ref.find(which);
    if (iter != m_map_json_array_ref.end()) {
        if (iter->second != nullptr) {
            delete (iter->second);
            iter->second = nullptr;
        }
        m_map_json_array_ref.erase(iter);
    }
    cJSON_ReplaceItemInArray(focus_data, which, json_struct);
    if (cJSON_GetArrayItem(focus_data, which) == nullptr) {
        return false;
    }
    return true;
}

JsonObject JsonObject::CreateJsonObjectByJsonFile(const s8* json_file_full_path, bool print) {
    try {
        if (FileBase::Exists(json_file_full_path) == false) {
            throw CommonException(0, "No File[%s]", json_file_full_path);
        }
        FileBase json_file(json_file_full_path, true);
        s32 json_size = json_file.Size();
        if (json_size <= 0) {
            throw CommonException(0, "File[%s] IS NULL", json_file_full_path);
        }
        LogD(TAG, "File[%s]Size[%d]\n", json_file_full_path, json_size);
        s8* json_str = new s8[json_size + 1];
        AutoFree auto_free([&] { delete[] json_str; });
        json_str[json_size] = 0;
        if (json_file.Read(json_str, json_size) <= 0) {
            throw CommonException(0, "File[%s] Read Exception!", json_file_full_path);
        }
        JsonObject json_obj(JsonObject::Minify(json_str));
        if (print) {
            LogD(TAG, "json[%s]:\n%s\n", json_file_full_path, json_obj.ToFormattedString().c_str());
        }
        return json_obj;
    }
    catch (CommonException& obj) {
        LogN_R(TAG, "error %s\n", obj.GetErrorMessage());
        return JsonObject();
    }
}

