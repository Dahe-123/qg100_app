/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_cjson.h
创建作者:
创建日期:2021/11/2
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_CJSON_H_
#define _AUTO_CJSON_H_
#include <stdio.h>
#include <string>
#include <map>
#include "system_define.h"
#include "cjson/cJSON.h"

//符合命名规范重新定义
typedef struct cJSON Cjson;

class JsonObject {
public:
    /********************************************************************
    * 函数名:CJsonObject
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:
    * 1：无功能构造
    * 2：根据一个json字符串构造
    * 3：根据一个对象指针构造
    * 4：根据一个对象引用构造
    ********************************************************************/
    JsonObject();
    JsonObject(const std::string& json_str);
    JsonObject(const JsonObject* json_object);
    JsonObject(const JsonObject& json_object);
    virtual ~JsonObject();
    /********************************************************************
    * 函数名:重载operator=
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:赋值构造
    ********************************************************************/
    JsonObject& operator=(const JsonObject& json_object);
    /********************************************************************
    * 函数名:重载operator==
    * 输　入:
    * 输　出:
    * 返  回:true：一致 false：不一致
    * 功  能:判断两个json对象是否一致
    ********************************************************************/
    bool operator==(const JsonObject& json_object) const;
    /********************************************************************
    * 函数名:Minify
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:去除json中的注释
    ********************************************************************/
    static std::string Minify(const std::string& str_json);
    /********************************************************************
    * 函数名:Parse
    * 输　入:str_json：待解析的字符串
    * 输　出:
    * 返  回:true：解析成功 false：解析失败
    * 功  能:json字符串解析
    ********************************************************************/
    bool Parse(const std::string& str_json);
    /********************************************************************
    * 函数名:Clear
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:清空对象内容
    ********************************************************************/
    void Clear();
    /********************************************************************
    * 函数名:IsEmpty
    * 输　入:
    * 输　出:
    * 返  回:true：空 false：非空
    * 功  能:判断对象内容是否为空
    ********************************************************************/
    bool IsEmpty() const;
    /********************************************************************
    * 函数名:IsArray
    * 输　入:
    * 输　出:
    * 返  回:true：是 false：不是（也包括没有内容的情况）
    * 功  能:判断对象内容是否为数组
    ********************************************************************/
    bool IsArray() const;
    /********************************************************************
    * 函数名:ToString
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得无格式json串
    ********************************************************************/
    std::string ToString() const;
    /********************************************************************
    * 函数名:ToFormattedString
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得有格式json串
    ********************************************************************/
    std::string ToFormattedString() const;
    /********************************************************************
    * 函数名:GetErrMsg
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得错误信息
    ********************************************************************/
    const std::string& GetErrMsg() const;
    /********************************************************************
    * 函数名:AddEmptySubObject
    * 输　入:str_key：关键字
    * 输　出:
    * 返  回:
    * 功  能:添加一个空对象
    ********************************************************************/
    bool AddEmptySubObject(const std::string& str_key);
    /********************************************************************
    * 函数名:AddEmptySubArray
    * 输　入:str_key：关键字
    * 输　出:
    * 返  回:
    * 功  能:添加一个空数组
    ********************************************************************/
    bool AddEmptySubArray(const std::string& str_key);
    /********************************************************************
    * 函数名:GetKey
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得对象的第一个关键字
    ********************************************************************/
    bool GetKey(std::string& str_key);
    /********************************************************************
    * 函数名:ResetTraversing
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:重置游标
    ********************************************************************/
    void ResetTraversing();
    /********************************************************************
    * 函数名:重载operator[]
    * 输　入:
    * 输　出:
    * 返  回:对象实体
    * 功  能:获得满足key条件的对象
    ********************************************************************/
    JsonObject& operator[](const std::string& str_key);
    /********************************************************************
    * 函数名:重载operator()
    * 输　入:
    * 输　出:
    * 返  回:内容，返回的所有格式都转换为字符串
    * 功  能:获得满足key条件的内容
    ********************************************************************/
    std::string operator()(const std::string& str_key) const;
    /********************************************************************
    * 函数名:Get
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:根据关键字，获取对应内容
    ********************************************************************/
    bool Get(const std::string& str_key, JsonObject& json_object) const;
    bool Get(const std::string& str_key, std::string& str_value) const;
    bool Get(const std::string& str_key, s32& value) const;
    bool Get(const std::string& str_key, u32& value) const;
    bool Get(const std::string& str_key, s64& value) const;
    bool Get(const std::string& str_key, u64& value) const;
    bool Get(const std::string& str_key, bool& value) const;
    bool Get(const std::string& str_key, f32& value) const;
    bool Get(const std::string& str_key, f64& value) const;
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得字段类型
    ********************************************************************/
    s32 GetValueType(const std::string& str_key) const;
    /********************************************************************
    * 函数名:IsNull
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:判断关键字对应的值是否是空
    ********************************************************************/
    bool IsNull(const std::string& str_key) const;
    /********************************************************************
    * 函数名:Add
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:根据关键字，添加对应内容
    ********************************************************************/
    bool Add(const std::string& str_key, const JsonObject& json_object);
    bool Add(const std::string& str_key, const std::string& str_value);
    bool Add(const std::string& str_key, s32 value);
    bool Add(const std::string& str_key, u32 value);
    bool Add(const std::string& str_key, s64 value);
    bool Add(const std::string& str_key, u64 value);
    bool Add(const std::string& str_key, bool value, bool value_again);
    bool Add(const std::string& str_key, f32 value);
    bool Add(const std::string& str_key, f64 value);
    /********************************************************************
    * 函数名:AddNull
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:添加一个空节点 "key":null
    ********************************************************************/
    bool AddNull(const std::string& str_key);
    /********************************************************************
    * 函数名:Delete
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:删除一个节点
    ********************************************************************/
    bool Delete(const std::string& str_key);
    /********************************************************************
    * 函数名:Replace
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:替换一个节点
    ********************************************************************/
    bool Replace(const std::string& str_key, const JsonObject& json_object);
    bool Replace(const std::string& str_key, const std::string& str_value);
    bool Replace(const std::string& str_key, s32 value);
    bool Replace(const std::string& str_key, u32 value);
    bool Replace(const std::string& str_key, s64 value);
    bool Replace(const std::string& str_key, u64 value);
    bool Replace(const std::string& str_key, bool value, bool value_again);
    bool Replace(const std::string& str_key, f32 value);
    bool Replace(const std::string& str_key, f64 value);
    bool ReplaceWithNull(const std::string& str_key);
    /********************************************************************
    * 函数名:GetArraySize
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得数组数量（大小）
    ********************************************************************/
    s32 GetArraySize();
    /********************************************************************
    * 函数名:重载operator[]
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:返回数组游标对象
    ********************************************************************/
    JsonObject& operator[](u32 which);
    /********************************************************************
    * 函数名:重载operator()
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:返回数组游标对象的内容
    ********************************************************************/
    std::string operator()(u32 which) const;
    /********************************************************************
    * 函数名:Get
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得数组对象的内容
    ********************************************************************/
    bool Get(s32 which, JsonObject& json_object) const;
    bool Get(s32 which, std::string& str_value) const;
    bool Get(s32 which, s32& value) const;
    bool Get(s32 which, u32& value) const;
    bool Get(s32 which, s64& value) const;
    bool Get(s32 which, u64& value) const;
    bool Get(s32 which, bool& value) const;
    bool Get(s32 which, f32& value) const;
    bool Get(s32 which, f64& value) const;
    /********************************************************************
    * 函数名:IsNull
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:判断关键字对应的值是否是空
    ********************************************************************/
    bool IsNull(s32 which) const;
    /********************************************************************
    * 函数名:Add
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:添加数组对象内容
    ********************************************************************/
    bool Add(const JsonObject& json_object);
    bool Add(const std::string& str_value);
    bool Add(s32 value);
    bool Add(u32 value);
    bool Add(s64 value);
    bool Add(u64 value);
    bool Add(s32 anywhere, bool value);
    bool Add(f32 value);
    bool Add(f64 value);
    /********************************************************************
    * 函数名:AddNull
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:添加一个空值
    ********************************************************************/
    bool AddNull();
    /********************************************************************
    * 函数名:AddAsFirst
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:在数组头部添加
    ********************************************************************/
    bool AddAsFirst(const JsonObject& json_object);
    bool AddAsFirst(const std::string& str_value);
    bool AddAsFirst(s32 value);
    bool AddAsFirst(u32 value);
    bool AddAsFirst(s64 value);
    bool AddAsFirst(u64 value);
    bool AddAsFirst(s32 anywhere, bool value);
    bool AddAsFirst(f32 value);
    bool AddAsFirst(f64 value);
    bool AddNullAsFirst();
    /********************************************************************
    * 函数名:Delete
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:删除一个数组节点
    ********************************************************************/
    bool Delete(s32 which);
    /********************************************************************
    * 函数名:Replace
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:替换一个数组节点
    ********************************************************************/
    bool Replace(s32 which, const JsonObject& json_object);
    bool Replace(s32 which, const std::string& str_value);
    bool Replace(s32 which, s32 value);
    bool Replace(s32 which, u32 value);
    bool Replace(s32 which, s64 value);
    bool Replace(s32 which, u64 value);
    bool Replace(s32 which, bool value, bool value_again);
    bool Replace(s32 which, f32 value);
    bool Replace(s32 which, f64 value);
    bool ReplaceWithNull(s32 which);

    static JsonObject CreateJsonObjectByJsonFile(const s8* json_file_full_path, bool print = true);
    Cjson* GetJsonData() const { return m_json_data; }
private:
    JsonObject(Cjson* json_data);

    Cjson* m_json_data;
    Cjson* m_ext_json_data_ref;
    Cjson* m_key_travers;
    std::string m_str_err_msg;
    std::map<u32, JsonObject*> m_map_json_array_ref;
    std::map<std::string, JsonObject*> m_map_json_object_ref;
};




#if 0
//demo
//一个包含多种类型的json，实现这个json，并在这个json上进行函数示例
{
    "count":30,
    "items" : [
    {
        "image":null,
            "published_at" : 1415478930,
            "tag" : "",
            "id" : "93464687",
            "votes" : {
            "down":-86,
                "up" : 578
        },
            "allow_comment" : true
    },
        {
            "image":null,
            "user" : {
                "created_at":"0",
                "icon" : "20141016154050.jpg"
            },
        }
        ]
}

int main() {
    //0.拼装这个json
    JsonObject json;
    json.Add("count", 30);
    json.AddEmptySubArray("items");
    JsonObject items;
    items.AddNull("image");
    items.Add("published_at", 1415478930);
    items.Add("tag", "");
    items.Add("id", "93464687");
    items.AddEmptySubObject("votes");
    items["votes"].Add("down", -86);
    items["votes"].Add("up", 578);
    json["items"].Add(items);
    items.Clear();
    items.AddNull("image");
    items.AddEmptySubObject("user");
    items["user"].Add("created_at", "0");
    items["user"].Add("icon", "20141016154050.jpg");
    json["items"].Add(items);
    items.Clear();
    std::cout << json.ToFormattedString() << std::endl;
    std::cout << "-------------------------------------------------------------------\n\n" << std::endl;

    //1.获得"published_at"的值
    u64 value = 0;
    json["items"][0].Get("published_at", value);
    std::cout << "published_at:" << value << std::endl;
    std::cout << "-------------------------------------------------------------------\n\n" << std::endl;

    //2.将"count":30,改为"count":100,
    json.Replace("count", 100);
    std::cout << json.ToFormattedString() << std::endl;
    std::cout << "-------------------------------------------------------------------\n\n" << std::endl;

    //3.将"votes":{"down":-86,"up" : 578},中的"down":-86改为"down":100
    json["items"][0]["votes"].Replace("down", 100);
    std::cout << json.ToFormattedString() << std::endl;
    std::cout << "-------------------------------------------------------------------\n\n" << std::endl;

    //4.打印"items"数组0中全部元素的key（键值）
    std::string key_str;
    while (json["items"][0].GetKey(key_str)) {
        std::cout << "key_str:  " << key_str << std::endl;
    }
    std::cout << "-------------------------------------------------------------------\n\n" << std::endl;

    //5.获得"items"数组数量
    std::cout << "items num is:" << json["items"].GetArraySize() << std::endl;
    std::cout << "-------------------------------------------------------------------\n\n" << std::endl;

    //6.删除"items"数组1中的"user"对象
    json["items"][1].Delete("user");
    std::cout << json.ToFormattedString() << std::endl;
    std::cout << "-------------------------------------------------------------------\n\n" << std::endl;
    */
#endif

#endif //_AUTO_CJSON_H_