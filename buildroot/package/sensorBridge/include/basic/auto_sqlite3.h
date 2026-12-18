/****************************************************************
Copyright(c) 2021-2020 
文件名称:sqlite3_wrapper.h
创建作者:
创建日期:2020/01/19
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_SQLITE3_H
#define _AUTO_SQLITE3_H
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
#include "third_party/sqlite3/sqlite3.h"
#include "system_define.h"
#include "basic/auto_exception.h"

#define CPPSQLITE_ERROR 1000

class SQLiteException : public ExceptionAbstract {
public:
    SQLiteException(const s32 error_code, s8* error_message, bool delete_flag = true);
    SQLiteException(const SQLiteException& object);
    virtual ~SQLiteException();
    s8* GetErrorMessage();
    static const s8* ErrorCodeAsString(s32 error_code);
private:
    const s32 ErrorCode();
    s32 m_error_code;
};


class SQLiteBuffer {
public:
    SQLiteBuffer();
    ~SQLiteBuffer();
    const s8* Format(const s8* format, ...);
    operator const s8* ();
    void Clear();
private:
    s8* m_buf;
};

class SQLiteQuery {
public:
    SQLiteQuery();
    SQLiteQuery(const SQLiteQuery& object);
    SQLiteQuery(sqlite3* db_handle, sqlite3_stmt* stmt, bool eof, bool own_stmt = true);
    SQLiteQuery& operator=(const SQLiteQuery& object);
    virtual ~SQLiteQuery();

    s32 NumFields();

    s32 FieldIndex(const s8* field);
    const s8* FieldName(s32 col);

    const s8* FieldDeclType(s32 col);
    s32 FieldDataType(s32 col);

    const s8* FieldValue(s32 field);
    const s8* FieldValue(const s8* field);

    s32 GetIntField(s32 field, s32 null_value = 0);
    s32 GetIntField(const s8* field, s32 null_value = 0);

    s64 GetInt64Field(s32 field, s64 null_value = 0);
    s64 GetInt64Field(const s8* field, s64 null_value = 0);

    f64 GetFloatField(s32 field, f64 null_value = 0.0);
    f64 GetFloatField(const s8* field, f64 null_value = 0.0);

    const s8* GetStringField(s32 field, const s8* null_value = "");
    const s8* GetStringField(const s8* field, const s8* null_value = "");

    const u8* GetBlobField(s32 field, s32& len);
    const u8* GetBlobField(const s8* field, s32& len);

    bool FieldIsNull(s32 field);
    bool FieldIsNull(const s8* field);

    bool Eof();

    void NextRow();

    void Finalize();

private:
    void CheckVM();

    sqlite3* m_db_handle;
    sqlite3_stmt* m_stmt;
    bool m_eof;
    s32 m_cols;
    bool m_own_stmt;
};


class SQLiteTable {
public:
    SQLiteTable();
    SQLiteTable(const SQLiteTable& object);
    SQLiteTable(s8** result, s32 row, s32 col);
    virtual ~SQLiteTable();
    SQLiteTable& operator=(const SQLiteTable& object);

    s32 NumFields();

    s32 NumRows();

    const s8* FieldName(s32 col);

    const s8* FieldValue(s32 field);
    const s8* FieldValue(const s8* field);

    s32 GetIntField(s32 field, s32 null_value = 0);
    s32 GetIntField(const s8* field, s32 null_value = 0);

    f64 GetFloatField(s32 field, f64 null_value = 0.0);
    f64 GetFloatField(const s8* field, f64 null_value = 0.0);

    const s8* GetStringField(s32 field, const s8* null_value = "");
    const s8* GetStringField(const s8* field, const s8* null_value = "");

    bool FieldIsNull(s32 field);
    bool FieldIsNull(const s8* field);

    void SetRow(s32 row);

    void Finalize();
private:
    void CheckResults();

    s32 m_cols;
    s32 m_rows;
    s32 m_current_row;
    s8** m_result;
};


class SQLiteStatement {
public:
    SQLiteStatement();
    SQLiteStatement(const SQLiteStatement& object);
    SQLiteStatement(sqlite3* db_handle, sqlite3_stmt* stmt);
    virtual ~SQLiteStatement();
    SQLiteStatement& operator=(const SQLiteStatement& object);

    s32 ExecDML();
    s64 GetLastRowid();

    SQLiteQuery ExecQuery();
    void Bind(s32 param, const s64 value);
    void Bind(s32 param, const s8* value);
    void Bind(s32 param, const s32 value);
    void Bind(s32 param, const f64 value);
    void Bind(s32 param, const void* value, s32 len);
    void BindNull(s32 param);

    s32 BindParameterIndex(const s8* param);
    void Bind(const s8* param, const s64  value);
    void Bind(const s8* param, const s8* value);
    void Bind(const s8* param, const s32 value);
    void Bind(const s8* param, const f64 value);
    void Bind(const s8* param, const void* value, s32 len);
    void BindNull(const s8* param);

    void Reset();

    void Finalize();
private:
    void CheckDB();
    void CheckVM();

    sqlite3* m_db_handle;
    sqlite3_stmt* m_stmt;
};


class SQLiteDB {
public:
    SQLiteDB();
    SQLiteDB(const SQLiteDB& db);
    virtual ~SQLiteDB();
    /********************************************************************
    * 函数名:Open Close
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:打开关闭数据库
    ********************************************************************/
    void Open(const s8* file, u32 busy_time = 6000);
    void Close();
    /********************************************************************
    * 函数名:TableExists
    * 输　入:
    * 输　出:
    * 返  回:true：存在 flase：不存在
    * 功  能:检查表是否存在
    ********************************************************************/
    bool TableExists(const s8* table_name);
    /********************************************************************
    * 函数名:ExecDML
    * 输　入:
    * 输　出:
    * 返  回:>0：修改所在列 错误抛出异常
    * 功  能:执行增/删/改语句
    ********************************************************************/
    s32 ExecDML(const s8* sql);
    /********************************************************************
    * 函数名:ExecScalar
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:标量查询，比如select count这种只有一个结果的
    ********************************************************************/
    s32 ExecScalar(const s8* sql, s32 null_value = 0);
    /********************************************************************
    * 函数名:ExecDQL
    * 输　入:
    * 输　出:
    * 返  回:查询对象
    * 功  能:执行一个标准查询，包含prepare和step步骤
    ********************************************************************/
    SQLiteQuery ExecDQL(const s8* sql);
    /********************************************************************
    * 函数名:GetTable
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:查询表信内容
    ********************************************************************/
    SQLiteTable GetTable(const s8* sql);
    /********************************************************************
    * 函数名:CompileStatement
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:语句操作
    ********************************************************************/
    SQLiteStatement CompileStatement(const s8* sql);
    /********************************************************************
    * 函数名:LastRowId
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得左后插入行的rowid
    ********************************************************************/
    s64 LastRowId();

    void Interrupt() { sqlite3_interrupt(m_db_handle); }

    void SetBusyTimeout(s32 msecs);

    static const s8* SQLiteVersion() { return SQLITE_VERSION; }
    static const s8* SQLiteHeaderVersion() { return SQLITE_VERSION; }
    static const s8* SQLiteLibraryVersion() { return sqlite3_libversion(); }
    static s32 SQLiteLibraryVersionNumber() { return sqlite3_libversion_number(); }

    bool IsAutoCommitOn();

private:
    sqlite3_stmt* Compile(const s8* szSQL);

    void CheckDB();

    sqlite3* m_db_handle;
    s32 m_busy_timeout;
};
/*
1、数据查询语言DQL:数据查询语言DQL基本结构是由SELECT子句，FROM子句，WHERE子句组成的查询块：
   SELECT <字段名表>   FROM <表或视图名>   WHERE <查询条件>
2、数据操纵语言DML:数据操纵语言DML主要有三种形式：
1) 插入：INSERT
2) 更新：UPDATE
3) 删除：DELETE
3、数据定义语言DDL:数据定义语言DDL用来创建数据库中的各种对象、表、视图、索引、同义词、聚簇等如：
CREATE TABLE（表） / VIEW（视图） / INDEX（索引） / SYN（同义词） / CLUSTER（簇）
4、数据控制语言DCL：数据控制语言DCL用来授予或回收访问数据库的某种特权，并控制数据库操纵事务发生的
   时间及效果，对数据库实行监视等。如：
1) GRANT：授权。
2) ROLLBACK[WORK] TO[SAVEPOINT]：回退到某一点。
回滚-- - ROLLBACK
回滚命令使数据库状态回到上次最后提交的状态。其格式为：
SQL > ROLLBACK;
3) COMMIT[WORK]：提交。
*/
/*
demo
s32 main() {
    try {
        //创建表：
        SQLiteDB db;
        db.Open("test.db");
        db.TableExists("emp");//判断表是否存在
        db.ExecDML("create table emp(empno int, empname char(20));");
        db.ExecDML("create table emp1(empno integer primary key, empname char(20));");//创建带自动增量主键的表
        db.ExecDML("create table bindata(desc char(10), data blob);");//创建存储二进制数据的表
        //删除表：
        db.ExecDML("drop table emp1;");
        //插入记录：
        int nRows = db.ExecDML("insert into emp values (7, 'David Beckham');");
        //事务提交插入记录：
        int nRowsToCreate(20);
        db.ExecDML("begin transaction;");
        for (int i = 0; i < nRowsToCreate; i++) {
            char buf[128];
            sprintf_s(buf, "insert into emp values (%d, 'Empname%06d');", i, i);
            db.ExecDML(buf);
        }
        db.ExecDML("commit transaction;");
        //通过%Q 将参数二格式化成可插入的值
        SQLiteBuffer bufSQL;
        bufSQL.Format("insert into emp (empname) values (%Q);", "He's bad");
        db.ExecDML(bufSQL);
        bufSQL.Format("insert into emp (empname) values (%Q);", NULL);
        db.ExecDML(bufSQL);
        //二进制数据的插入
        SQLiteBuffer bufSQL1;
        unsigned char bin[256];
        SQLiteBinary blob;
        for (int i = 0; i < sizeof bin; i++) {
            bin[i] = i;
        }
        blob.SetBinary(bin, sizeof bin);
        bufSQL1.Format("insert into bindata values ('testing', %Q);", blob.GetEncoded());
        db.ExecDML(bufSQL1);
        //通过占位符插入数据
        int nRowsToCreate1(20);
        db.ExecDML("begin transaction;");
        SQLiteStatement stmt = db.CompileStatement("insert into emp values (?, ?);");
        for (int i = 0; i < nRowsToCreate1; i++) {
            char buf[16];
            sprintf_s(buf, "EmpName%06d", i);
            stmt.Bind(1, i);
            stmt.Bind(2, buf);
            stmt.ExecDML();
        }
        //CppSQLite3Statement stmt2 = db.CompileStatement("insert into emp values (:p1, @p2);");
        //for (int i = 21; i < nRowsToCreate1; i++) {
        //    char buf[16];
        //    sprintf_s(buf, "EmpName%06d", i);
        //    stmt2.Bind(":p1", i);
        //    stmt2.Bind("@p2", buf);
        //    stmt2.ExecDML();
        //}
        db.ExecDML("commit transaction;");
        //更新记录/删除记录(与插入记录类似，可以使用事务及占位符)：
        int nRows1 = db.ExecDML("update emp set empname = 'Christiano Ronaldo' where empno = 7;");
        int nRows2 = db.ExecDML("delete from emp where empno = 7;");
        //查询记录：
        //例一：返回第一行第一例的数据（注意返回类型为int）
        int count = db.ExecScalar("select count(*) from emp;");
        //例二：遍历查询到的数据
        SQLiteQuery q = db.ExecDQL("select * from emp order by 1;");
        for (int fld = 0; fld < q.NumFields(); fld++) {
            cout << q.FieldName(fld) << "(" << q.FieldDeclType(fld) << ")|";
        }
        cout << endl;
        cout << endl;
        cout << endl;
        cout << endl;

        while (!q.Eof()) {
            printf("%s | %s\n", q.FieldValue(0), q.FieldValue(1));
            q.NextRow();
        }
        //例三：将查询结果保存到CppSQLite3Table，并遍历该表数据
        SQLiteTable t = db.GetTable("select * from emp order by 1;");
        for (int fld = 0; fld < t.NumFields(); fld++) {
            cout << t.FieldName(fld) << "|";
        }
        cout << endl;
        for (int row = 0; row < t.NumRows(); row++) {
            t.SetRow(row);
            for (int fld = 0; fld < t.NumFields(); fld++) {
                if (!t.FieldIsNull(fld))
                    cout << t.FieldValue(fld) << "|";
                else
                    cout << "NULL" << "|";
            }
            cout << endl;
        }
        //查询二进制数据；
        //unsigned char bin[256];
        SQLiteBinary blob1;
        SQLiteQuery q1 = db.ExecDQL("select data from bindata where desc = 'testing';");
        if (!q1.Eof()) {
            blob1.SetEncoded((unsigned char*)q1.FieldValue("data"));
        }
        q1.Finalize();
        const unsigned char* pbin = blob1.GetBinary();
    }
    catch (SQLiteException & object) {
        printf("%s\n", object.ErrorMessage());
    }
}
*/
#endif
