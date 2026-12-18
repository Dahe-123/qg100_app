/****************************************************************
Copyright(c) 2021-2020 
文件名称:sqlite3_wrapper.cpp
创建作者:
创建日期:2020/01/19
文件功能:
文件版本:v1.0
****************************************************************/
#include <cstdlib>
#include "basic/auto_sqlite3.h"
#include "basic/auto_free.h"

#define DO_NOT_FREE_MSG 0

int sqlite3_encode_binary(const unsigned char* in, int n, unsigned char* out);
int sqlite3_decode_binary(const unsigned char* in, unsigned char* out);

SQLiteException::SQLiteException(const s32 error_code, s8* error_message, bool delete_flag)
    : m_error_code(error_code) {
    m_error_message = sqlite3_mprintf("%s[%d]: %s",
                                      ErrorCodeAsString(error_code),
                                      error_code,
                                      error_message ? error_message : "");

    if (delete_flag && error_message) {
        sqlite3_free(error_message);
    }
}

SQLiteException::SQLiteException(const SQLiteException& object)
    : m_error_code(object.m_error_code) {
    m_error_message = 0;
    if (object.m_error_message) {
        m_error_message = sqlite3_mprintf("%s", object.m_error_message);
    }
}

const s8* SQLiteException::ErrorCodeAsString(s32 error_code) {
    switch (error_code) {
    case SQLITE_OK:         return "成功";
    case SQLITE_ERROR:      return "SQL错误或丢失数据库";
    case SQLITE_INTERNAL:   return "SQLite内部逻辑错误";
    case SQLITE_PERM:       return "拒绝访问";
    case SQLITE_ABORT:      return "回调函数请求取消操作";
    case SQLITE_BUSY:       return "数据库文件被锁定";
    case SQLITE_LOCKED:     return "数据库中的一个表被锁定";
    case SQLITE_NOMEM:      return "某次malloc()函数调用失败";
    case SQLITE_READONLY:   return "尝试写入一个只读数据库";
    case SQLITE_INTERRUPT:  return "操作被sqlite3_interupt()函数中断";
    case SQLITE_IOERR:      return "发生某些磁盘I/O错误";
    case SQLITE_CORRUPT:    return "数据库磁盘映像不正确";
    case SQLITE_NOTFOUND:   return "sqlite3_file_control()中出现未知操作数";
    case SQLITE_FULL:       return "因为数据库满导致插入失败";
    case SQLITE_CANTOPEN:   return "无法打开数据库文件";
    case SQLITE_PROTOCOL:   return "数据库锁定协议错误";
    case SQLITE_EMPTY:      return "数据库为空";
    case SQLITE_SCHEMA:     return "数据结构发生改变";
    case SQLITE_TOOBIG:     return "字符串或二进制数据超过大小限制 ";
    case SQLITE_CONSTRAINT: return "由于约束违例而取消";
    case SQLITE_MISMATCH:   return "数据类型不匹配";
    case SQLITE_MISUSE:     return "不正确的库使用 ";
    case SQLITE_NOLFS:      return "使用了操作系统不支持的功能";
    case SQLITE_AUTH:       return "授权失败";
    case SQLITE_FORMAT:     return "附加数据库格式错误";
    case SQLITE_RANGE:      return "传递给sqlite3_bind()的第二个参数超出范围";
    case SQLITE_NOTADB:     return "被打开的文件不是一个数据库文件";
    case SQLITE_ROW:        return "sqlite3_step()已经产生一个行结果";
    case SQLITE_DONE:       return "sqlite3_step()完成执行操作";
    default:                return "未知错误代码";
    }
}

const s32 SQLiteException::ErrorCode() {
    return m_error_code;
}

SQLiteException::~SQLiteException() {
    if (m_error_message) {
        sqlite3_free(m_error_message);
        m_error_message = nullptr;
    }
}

s8* SQLiteException::GetErrorMessage() {
    return m_error_message;
}

////////////////////////////////////////////////////////////////////////////////

SQLiteBuffer::SQLiteBuffer()
    : m_buf(nullptr) {

}

SQLiteBuffer::~SQLiteBuffer() {
    Clear();
}

void SQLiteBuffer::Clear() {
    if (m_buf) {
        sqlite3_free(m_buf);
        m_buf = nullptr;
    }
}

const s8* SQLiteBuffer::Format(const s8* format, ...) {
    Clear();
    va_list va;
    va_start(va, format);
    m_buf = sqlite3_vmprintf(format, va);
    va_end(va);
    return m_buf;
}

SQLiteBuffer::operator const s8* () {
    return m_buf;
}

////////////////////////////////////////////////////////////////////////////////

SQLiteQuery::SQLiteQuery()
    : m_stmt(nullptr), m_eof(true), m_cols(0), m_own_stmt(false) {

}

SQLiteQuery::SQLiteQuery(const SQLiteQuery& object) {
    m_stmt = object.m_stmt;
    const_cast<SQLiteQuery&>(object).m_stmt = nullptr;
    m_eof = object.m_eof;
    m_cols = object.m_cols;
    m_own_stmt = object.m_own_stmt;
}

SQLiteQuery::SQLiteQuery(sqlite3* db_handle, sqlite3_stmt* stmt, bool eof, bool own_stmt) {
    m_db_handle = db_handle;
    m_stmt = stmt;
    m_eof = eof;
    m_cols = sqlite3_column_count(m_stmt);
    m_own_stmt = own_stmt;  
}

SQLiteQuery::~SQLiteQuery() {
    try {
        Finalize();
    }
    catch (...) {
    }
}

SQLiteQuery& SQLiteQuery::operator=(const SQLiteQuery& object) {
    try {
        Finalize();
    }
    catch (...) {
    }
    m_stmt = object.m_stmt;
    const_cast<SQLiteQuery&>(object).m_stmt = nullptr;
    m_eof = object.m_eof;
    m_cols = object.m_cols;
    m_own_stmt = object.m_own_stmt;
    return *this;
}

s32 SQLiteQuery::NumFields() {
    CheckVM();
    return m_cols;
}

const s8* SQLiteQuery::FieldValue(s32 field) {
    CheckVM();

    if (field < 0 || field > m_cols - 1) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Invalid field index requested"),
                              DO_NOT_FREE_MSG);
    }

    return (const s8*)sqlite3_column_text(m_stmt, field);
}

const s8* SQLiteQuery::FieldValue(const s8* field) {
    s32 temp_field = FieldIndex(field);
    return (const s8*)sqlite3_column_text(m_stmt, temp_field);
}

s32 SQLiteQuery::GetIntField(s32 field, s32 null_value) {
    if (FieldDataType(field) == SQLITE_NULL) {
        return null_value;
    }
    else {
        return sqlite3_column_int(m_stmt, field);
    }
}

s32 SQLiteQuery::GetIntField(const s8* field, s32 null_value) {
    s32 temp_field = FieldIndex(field);
    return GetIntField(temp_field, null_value);
}

s64 SQLiteQuery::GetInt64Field(s32 field, s64 null_value) {
    if (FieldDataType(field) == SQLITE_NULL) {
        return null_value;
    }
    else {
        return sqlite3_column_int64(m_stmt, field);
    }
}

s64 SQLiteQuery::GetInt64Field(const s8* field, s64 null_value) {
    s32 temp_field = FieldIndex(field);
    return GetInt64Field(temp_field, null_value);
}

f64 SQLiteQuery::GetFloatField(s32 field, f64 null_value) {
    if (FieldDataType(field) == SQLITE_NULL) {
        return null_value;
    }
    else {
        return sqlite3_column_double(m_stmt, field);
    }
}

f64 SQLiteQuery::GetFloatField(const s8* field, f64 null_value) {
    s32 temp_field = FieldIndex(field);
    return GetFloatField(temp_field, null_value);
}

const s8* SQLiteQuery::GetStringField(s32 field, const s8* null_value) {
    if (FieldDataType(field) == SQLITE_NULL) {
        return null_value;
    }
    else {
        return (const s8*)sqlite3_column_text(m_stmt, field);
    }
}

const s8* SQLiteQuery::GetStringField(const s8* field, const s8* null_value/*=""*/) {
    s32 temp_field = FieldIndex(field);
    return GetStringField(temp_field, null_value);
}

const u8* SQLiteQuery::GetBlobField(s32 field, s32& len) {
    CheckVM();

    if (field < 0 || field > m_cols - 1) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Invalid field index requested"),
                              DO_NOT_FREE_MSG);
    }

    len = sqlite3_column_bytes(m_stmt, field);
    return (const u8*)sqlite3_column_blob(m_stmt, field);
}

const u8* SQLiteQuery::GetBlobField(const s8* field, s32& len) {
    s32 temp_field = FieldIndex(field);
    return GetBlobField(temp_field, len);
}

bool SQLiteQuery::FieldIsNull(s32 field) {
    return (FieldDataType(field) == SQLITE_NULL);
}

bool SQLiteQuery::FieldIsNull(const s8* field) {
    s32 temp_field = FieldIndex(field);
    return (FieldDataType(temp_field) == SQLITE_NULL);
}

s32 SQLiteQuery::FieldIndex(const s8* field) {
    CheckVM();

    if (field) {
        for (s32 x = 0; x < m_cols; x++) {
            const s8* temp = sqlite3_column_name(m_stmt, x);
            if (strcmp(field, temp) == 0) {
                return x;
            }
        }
    }

    throw SQLiteException(CPPSQLITE_ERROR,
                          ForceCast<s8*>("Invalid field name requested"),
                          DO_NOT_FREE_MSG);
}

const s8* SQLiteQuery::FieldName(s32 col) {
    CheckVM();

    if (col < 0 || col > m_cols - 1) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Invalid field index requested"),
                              DO_NOT_FREE_MSG);
    }

    return sqlite3_column_name(m_stmt, col);
}

const s8* SQLiteQuery::FieldDeclType(s32 col) {
    CheckVM();

    if (col < 0 || col > m_cols - 1) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Invalid field index requested"),
                              DO_NOT_FREE_MSG);
    }

    return sqlite3_column_decltype(m_stmt, col);
}

s32 SQLiteQuery::FieldDataType(s32 col) {
    CheckVM();
    if (col < 0 || col > m_cols - 1) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Invalid field index requested"),
                              DO_NOT_FREE_MSG);
    }
    return sqlite3_column_type(m_stmt, col);
}

bool SQLiteQuery::Eof() {
    CheckVM();
    return m_eof;
}

void SQLiteQuery::NextRow() {
    CheckVM();

    s32 ret = sqlite3_step(m_stmt);
    if (ret == SQLITE_DONE) {
        // no rows
        m_eof = true;
    }
    else if (ret == SQLITE_ROW) {
        // more rows, nothing to do
    }
    else {
        ret = sqlite3_finalize(m_stmt);
        m_stmt = nullptr;
        const s8* error_str = sqlite3_errmsg(m_db_handle);
        throw SQLiteException(ret, ForceCast<s8*>(error_str));
    }
}

void SQLiteQuery::Finalize() {
    if (m_stmt && m_own_stmt) {
        s32 ret = sqlite3_finalize(m_stmt);
        m_stmt = nullptr;
        if (ret != SQLITE_OK) {
            const s8* error_str = sqlite3_errmsg(m_db_handle);
            throw SQLiteException(ret, ForceCast<s8*>(error_str));
        }
    }
}

void SQLiteQuery::CheckVM() {
    if (m_stmt == nullptr) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Null Virtual Machine pointer"),
                              DO_NOT_FREE_MSG);
    }
}

////////////////////////////////////////////////////////////////////////////////

SQLiteTable::SQLiteTable()
    : m_result(nullptr), m_rows(0), m_cols(0), m_current_row(0) {

}

SQLiteTable::SQLiteTable(const SQLiteTable& object) {
    m_result = object.m_result;

    const_cast<SQLiteTable&>(object).m_result = nullptr;
    m_rows = object.m_rows;
    m_cols = object.m_cols;
    m_current_row = object.m_current_row;
}

SQLiteTable::SQLiteTable(s8** result, s32 rows, s32 cols) {
    m_result = result;
    m_rows = rows;
    m_cols = cols;
    m_current_row = 0;
}

SQLiteTable::~SQLiteTable() {
    try {
        Finalize();
    }
    catch (...) {
    }
}

SQLiteTable& SQLiteTable::operator=(const SQLiteTable& object) {
    try {
        Finalize();
    }
    catch (...) {
    }
    m_result = object.m_result;
    const_cast<SQLiteTable&>(object).m_result = nullptr;
    m_rows = object.m_rows;
    m_cols = object.m_cols;
    m_current_row = object.m_current_row;
    return *this;
}

void SQLiteTable::Finalize() {
    if (m_result) {
        sqlite3_free_table(m_result);
        m_result = nullptr;
    }
}

s32 SQLiteTable::NumFields() {
    CheckResults();
    return m_cols;
}

s32 SQLiteTable::NumRows() {
    CheckResults();
    return m_rows;
}

const s8* SQLiteTable::FieldValue(s32 field) {
    CheckResults();

    if (field < 0 || field > m_cols - 1) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Invalid field index requested"),
                              DO_NOT_FREE_MSG);
    }

    s32 index = (m_current_row * m_cols) + m_cols + field;
    return m_result[index];
}

const s8* SQLiteTable::FieldValue(const s8* field) {
    CheckResults();

    if (field) {
        for (s32 x = 0; x < m_cols; x++) {
            if (strcmp(field, m_result[x]) == 0) {
                s32 nIndex = (m_current_row * m_cols) + m_cols + x;
                return m_result[nIndex];
            }
        }
    }

    throw SQLiteException(CPPSQLITE_ERROR,
                          ForceCast<s8*>("Invalid field name requested"),
                          DO_NOT_FREE_MSG);
}

s32 SQLiteTable::GetIntField(s32 field, s32 null_value) {
    if (FieldIsNull(field)) {
        return null_value;
    }
    else {
        return atoi(FieldValue(field));
    }
}

s32 SQLiteTable::GetIntField(const s8* field, s32 null_value/*=0*/) {
    if (FieldIsNull(field)) {
        return null_value;
    }
    else {
        return atoi(FieldValue(field));
    }
}

f64 SQLiteTable::GetFloatField(s32 field, f64 null_value/*=0.0*/) {
    if (FieldIsNull(field)) {
        return null_value;
    }
    else {
        return atof(FieldValue(field));
    }
}

f64 SQLiteTable::GetFloatField(const s8* field, f64 null_value) {
    if (FieldIsNull(field)) {
        return null_value;
    }
    else {
        return atof(FieldValue(field));
    }
}

const s8* SQLiteTable::GetStringField(s32 field, const s8* null_value) {
    if (FieldIsNull(field)) {
        return null_value;
    }
    else {
        return FieldValue(field);
    }
}

const s8* SQLiteTable::GetStringField(const s8* field, const s8* null_value) {
    if (FieldIsNull(field)) {
        return null_value;
    }
    else {
        return FieldValue(field);
    }
}

bool SQLiteTable::FieldIsNull(s32 field) {
    CheckResults();
    return (FieldValue(field) == nullptr);
}

bool SQLiteTable::FieldIsNull(const s8* field) {
    CheckResults();
    return (FieldValue(field) == 0);
}

const s8* SQLiteTable::FieldName(s32 col) {
    CheckResults();

    if (col < 0 || col > m_cols - 1) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Invalid field index requested"),
                              DO_NOT_FREE_MSG);
    }

    return m_result[col];
}

void SQLiteTable::SetRow(s32 row) {
    CheckResults();

    if (row < 0 || row > m_rows - 1) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Invalid row index requested"),
                              DO_NOT_FREE_MSG);
    }

    m_current_row = row;
}

void SQLiteTable::CheckResults() {
    if (m_result == nullptr) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Null Results pointer"),
                              DO_NOT_FREE_MSG);
    }
}

////////////////////////////////////////////////////////////////////////////////

SQLiteStatement::SQLiteStatement()
    : m_db_handle(nullptr), m_stmt(nullptr) {

}

SQLiteStatement::SQLiteStatement(const SQLiteStatement& object) {
    m_db_handle = object.m_db_handle;
    m_stmt = object.m_stmt;
    const_cast<SQLiteStatement&>(object).m_stmt = 0;
}

SQLiteStatement::SQLiteStatement(sqlite3* handle, sqlite3_stmt* stmt) {
    m_db_handle = handle;
    m_stmt = stmt;
}

SQLiteStatement::~SQLiteStatement() {
    try {
        Finalize();
    }
    catch (...) {
    }
}

SQLiteStatement& SQLiteStatement::operator=(const SQLiteStatement& object) {
    m_db_handle = object.m_db_handle;
    m_stmt = object.m_stmt;
    // Only one object can own VM
    const_cast<SQLiteStatement&>(object).m_stmt = nullptr;
    return *this;
}

s32 SQLiteStatement::ExecDML() {
    CheckDB();
    CheckVM();

    const s8* error_str = nullptr;

    s32 ret = sqlite3_step(m_stmt);
    if (ret == SQLITE_DONE) {
        s32 rows_changed = sqlite3_changes(m_db_handle);
        ret = sqlite3_reset(m_stmt);
        if (ret != SQLITE_OK) {
            error_str = sqlite3_errmsg(m_db_handle);
            throw SQLiteException(ret, ForceCast<s8*>(error_str));
        }
        return rows_changed;
    }
    else {
        ret = sqlite3_reset(m_stmt);
        error_str = sqlite3_errmsg(m_db_handle);
        throw SQLiteException(ret, ForceCast<s8*>(error_str));
    }
}

s64 SQLiteStatement::GetLastRowid() {
    CheckDB();
    CheckVM();
    return sqlite3_last_insert_rowid(m_db_handle);
}

SQLiteQuery SQLiteStatement::ExecQuery() {
    CheckDB();
    CheckVM();

    s32 ret = sqlite3_step(m_stmt);
    if (ret == SQLITE_DONE) {
        // no rows
        return SQLiteQuery(m_db_handle, m_stmt, true/*eof*/, false);
    }
    else if (ret == SQLITE_ROW) {
        // at least 1 row
        return SQLiteQuery(m_db_handle, m_stmt, false/*eof*/, false);
    }
    else {
        ret = sqlite3_reset(m_stmt);
        const s8* error_str = sqlite3_errmsg(m_db_handle);
        throw SQLiteException(ret, ForceCast<s8*>(error_str));
    }
}

void SQLiteStatement::Bind(s32 param, const s64  value) {
    CheckVM();
    s32 ret = sqlite3_bind_int64(m_stmt, param, value);
    if (ret != SQLITE_OK) {
        throw SQLiteException(ret,
                              ForceCast<s8*>("Error binding string param"),
                              DO_NOT_FREE_MSG);
    }
}

void SQLiteStatement::Bind(s32 param, const s8* value) {
    CheckVM();

    s32 ret = sqlite3_bind_text(m_stmt, param, value, -1, SQLITE_TRANSIENT);
    if (ret != SQLITE_OK) {
        throw SQLiteException(ret,
                              ForceCast<s8*>("Error binding string param"),
                              DO_NOT_FREE_MSG);
    }
}

void SQLiteStatement::Bind(s32 param, const s32 value) {
    CheckVM();
    s32 ret = sqlite3_bind_int(m_stmt, param, value);
    if (ret != SQLITE_OK) {
        throw SQLiteException(ret,
                              ForceCast<s8*>("Error binding s32 param"),
                              DO_NOT_FREE_MSG);
    }
}

void SQLiteStatement::Bind(s32 param, const f64 value) {
    CheckVM();
    s32 ret = sqlite3_bind_double(m_stmt, param, value);
    if (ret != SQLITE_OK) {
        throw SQLiteException(ret,
                              ForceCast<s8*>("Error binding f64 param"),
                              DO_NOT_FREE_MSG);
    }
}

void SQLiteStatement::Bind(s32 param, const void* value, s32 len) {
    CheckVM();
    s32 ret = sqlite3_bind_blob(m_stmt, param, value, len, SQLITE_TRANSIENT);
    if (ret != SQLITE_OK) {
        throw SQLiteException(ret,
                              ForceCast<s8*>("Error binding blob param"),
                              DO_NOT_FREE_MSG);
    }
}

void SQLiteStatement::BindNull(s32 param) {
    CheckVM();
    s32 ret = sqlite3_bind_null(m_stmt, param);
    if (ret != SQLITE_OK) {
        throw SQLiteException(ret,
                              ForceCast<s8*>("Error binding NULL param"),
                              DO_NOT_FREE_MSG);
    }
}

s32 SQLiteStatement::BindParameterIndex(const s8* param) {
    CheckVM();

    s32 temp_param = sqlite3_bind_parameter_index(m_stmt, param);

    s32 nn = sqlite3_bind_parameter_count(m_stmt);
    const s8* sz1 = sqlite3_bind_parameter_name(m_stmt, 1);
    const s8* sz2 = sqlite3_bind_parameter_name(m_stmt, 2);

    if (!temp_param) {
        s8 buf[128];
        sprintf(buf, "Parameter '%s' is not valid for this statement", param);
        throw SQLiteException(CPPSQLITE_ERROR, buf, DO_NOT_FREE_MSG);
    }

    return temp_param;
}

void SQLiteStatement::Bind(const s8* param, const s64 value) {
    s32 temp_param = BindParameterIndex(param);
    Bind(temp_param, value);
}

void SQLiteStatement::Bind(const s8* param, const s8* value) {
    s32 temp_param = BindParameterIndex(param);
    Bind(temp_param, value);
}

void SQLiteStatement::Bind(const s8* param, const s32 value) {
    s32 temp_param = BindParameterIndex(param);
    Bind(temp_param, value);
}

void SQLiteStatement::Bind(const s8* param, const f64 value) {
    s32 temp_param = BindParameterIndex(param);
    Bind(temp_param, value);
}

void SQLiteStatement::Bind(const s8* param, const void* value, s32 len) {
    s32 temp_param = BindParameterIndex(param);
    Bind(temp_param, value, len);
}

void SQLiteStatement::BindNull(const s8* param) {
    s32 temp_param = BindParameterIndex(param);
    BindNull(temp_param);
}

void SQLiteStatement::Reset() {
    if (m_stmt) {
        s32 ret = sqlite3_reset(m_stmt);
        if (ret != SQLITE_OK) {
            const s8* error_str = sqlite3_errmsg(m_db_handle);
            throw SQLiteException(ret, ForceCast<s8*>(error_str));
        }
    }
}

void SQLiteStatement::Finalize() {
    if (m_stmt) {
        s32 ret = sqlite3_finalize(m_stmt);
        m_stmt = nullptr;

        if (ret != SQLITE_OK) {
            const s8* error_str = sqlite3_errmsg(m_db_handle);
            throw SQLiteException(ret, ForceCast<s8*>(error_str));
        }
    }
}

void SQLiteStatement::CheckDB() {
    if (m_db_handle == nullptr) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Database not open"),
                              DO_NOT_FREE_MSG);
    }
}

void SQLiteStatement::CheckVM() {
    if (m_stmt == nullptr) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Null Virtual Machine pointer"),
                              DO_NOT_FREE_MSG);
    }
}

////////////////////////////////////////////////////////////////////////////////

SQLiteDB::SQLiteDB()
    : m_db_handle(nullptr), m_busy_timeout(60000) {

}

SQLiteDB::SQLiteDB(const SQLiteDB& db)
    : m_db_handle(db.m_db_handle), m_busy_timeout(60000) {

}

SQLiteDB::~SQLiteDB() {
    try {
        Close();
    }
    catch (...) {
    }
}

void SQLiteDB::Open(const s8* file, u32 busy_time) {
    if (m_db_handle) {
        return;
    }
    s32 ret = sqlite3_open(file, &m_db_handle);
    if (ret != SQLITE_OK) {
        const s8* error_str = sqlite3_errmsg(m_db_handle);
        throw SQLiteException(ret, ForceCast<s8*>(error_str));
    }
    SetBusyTimeout(busy_time);
}

void SQLiteDB::Close() {
    if (m_db_handle) {
        if (sqlite3_close(m_db_handle) == SQLITE_OK) {
            m_db_handle = 0;
        }
        else {
            throw SQLiteException(CPPSQLITE_ERROR,
                                  ForceCast<s8*>("Unable to close database"),
                                  DO_NOT_FREE_MSG);
        }
    }
}

SQLiteStatement SQLiteDB::CompileStatement(const s8* sql) {
    CheckDB();

    sqlite3_stmt* stmt = Compile(sql);
    return SQLiteStatement(m_db_handle, stmt);
}

bool SQLiteDB::TableExists(const s8* table_name) {
    SQLiteBuffer sql_buffer;
    s32 ret = ExecScalar(sql_buffer.Format("select count(*) from sqlite_master where type='table' and lower(name)=lower('%s')", table_name));
    return (ret > 0);
}

s32 SQLiteDB::ExecDML(const s8* sql) {
    CheckDB();

    s8* error_code = nullptr;
    s32 ret = sqlite3_exec(m_db_handle, sql, nullptr, nullptr, &error_code);
    if (ret == SQLITE_OK) {
        return sqlite3_changes(m_db_handle);
    }
    else {
        throw SQLiteException(ret, error_code);
    }
}

SQLiteQuery SQLiteDB::ExecDQL(const s8* sql) {
    CheckDB();

    sqlite3_stmt* stmt = Compile(sql);

    s32 ret = sqlite3_step(stmt);
    if (ret == SQLITE_DONE) {
        // no rows
        return SQLiteQuery(m_db_handle, stmt, true/*eof*/);
    }
    else if (ret == SQLITE_ROW) {
        // at least 1 row
        return SQLiteQuery(m_db_handle, stmt, false/*eof*/);
    }
    else {
        ret = sqlite3_finalize(stmt);
        const s8* error_str = sqlite3_errmsg(m_db_handle);
        throw SQLiteException(ret, ForceCast<s8*>(error_str));
    }
}

s32 SQLiteDB::ExecScalar(const s8* sql, s32 null_value) {
    SQLiteQuery q = ExecDQL(sql);

    if (q.Eof() || q.NumFields() < 1) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Invalid scalar query"),
                              DO_NOT_FREE_MSG);
    }

    return q.GetIntField(0, null_value);
}

SQLiteTable SQLiteDB::GetTable(const s8* sql) {
    CheckDB();

    s8* error_str = nullptr;
    s8** result = nullptr;
    s32 ret;
    s32 rows(0);
    s32 cols(0);

    ret = sqlite3_get_table(m_db_handle, sql, &result, &rows, &cols, &error_str);
    if (ret == SQLITE_OK) {
        return SQLiteTable(result, rows, cols);
    }
    else {
        throw SQLiteException(ret, error_str);
    }
}

s64 SQLiteDB::LastRowId() {
    return sqlite3_last_insert_rowid(m_db_handle);
}

void SQLiteDB::SetBusyTimeout(s32 msecs) {
    m_busy_timeout = msecs;
    sqlite3_busy_timeout(m_db_handle, m_busy_timeout);
}

void SQLiteDB::CheckDB() {
    if (!m_db_handle) {
        throw SQLiteException(CPPSQLITE_ERROR,
                              ForceCast<s8*>("Database not open"),
                              DO_NOT_FREE_MSG);
    }
}

sqlite3_stmt* SQLiteDB::Compile(const s8* sql) {
    CheckDB();

    const s8* tail = nullptr;
    sqlite3_stmt* stmt;
    s32 ret = sqlite3_prepare_v2(m_db_handle, sql, -1, &stmt, &tail);
    if (ret != SQLITE_OK) {
        const s8* error_str = sqlite3_errmsg(m_db_handle);
        throw SQLiteException(ret,
                              ForceCast<s8*>(error_str),
                              DO_NOT_FREE_MSG);
    }
    return stmt;
}

bool SQLiteDB::IsAutoCommitOn() {
    CheckDB();
    return (sqlite3_get_autocommit(m_db_handle) ? true : false);
}


int sqlite3_encode_binary(const unsigned char* in, int n, unsigned char* out) {
    int i, j, e, m;
    int cnt[256];
    if (n <= 0) {
        out[0] = 'x';
        out[1] = 0;
        return 1;
    }
    memset(cnt, 0, sizeof(cnt));
    for (i = n - 1; i >= 0; i--) {
        cnt[in[i]]++;
    }
    m = n;
    for (i = 1; i < 256; i++) {
        int sum;
        if (i == '\'') {
            continue;
        }
        sum = cnt[i] + cnt[(i + 1) & 0xff] + cnt[(i + '\'') & 0xff];
        if (sum < m) {
            m = sum;
            e = i;
            if (m == 0) {
                break;
            }
        }
    }
    out[0] = e;
    j = 1;
    for (i = 0; i < n; i++) {
        int c = (in[i] - e) & 0xff;
        if (c == 0) {
            out[j++] = 1;
            out[j++] = 1;
        }
        else if (c == 1) {
            out[j++] = 1;
            out[j++] = 2;
        }
        else if (c == '\'') {
            out[j++] = 1;
            out[j++] = 3;
        }
        else {
            out[j++] = c;
        }
    }
    out[j] = 0;
    return j;
}

int sqlite3_decode_binary(const unsigned char* in, unsigned char* out) {
    int i, c, e;
    e = *(in++);
    i = 0;
    while ((c = *(in++)) != 0) {
        if (c == 1) {
            c = *(in++);
            if (c == 1) {
                c = 0;
            }
            else if (c == 2) {
                c = 1;
            }
            else if (c == 3) {
                c = '\'';
            }
            else {
                return -1;
            }
        }
        out[i++] = (c + e) & 0xff;
    }
    return i;
}
