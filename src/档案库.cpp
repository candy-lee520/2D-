/* prj1: source file "prj1830.cpp"
   contains file_save(), file_load(), file_backup() ...
   档案库采用二进制文件: 文件头(魔数+版本+记录数+校验和) + 记录数组。
   校验和用于识别被破坏的档案文件 —— 这是"容错"的体现。
*/
#include "prj1a.h"
#include "prj1b.h"

typedef struct tagFileHead {
    char         magic[4];      /* "CYJZ" */
    int          version;       /* 档案格式版本 */
    int          count;         /* 记录条数 */
    unsigned int sum;           /* 记录区校验和 */
} FileHead;

static unsigned int rec_sum(Record* r, int n)
{
    unsigned int s = 0;
    int i;
    unsigned char* p = (unsigned char*)r;
    int bytes = n * (int)sizeof(Record);
    for (i = 0; i < bytes; i++) s = s * 131u + p[i];
    return s;
}

int file_exists(const char* path)
{
    FILE* fp;
    if (!path) return FALSE;
    fp = fopen(path, "rb");
    if (!fp) return FALSE;
    fclose(fp);
    return TRUE;
}

/* 原子保存: 先写临时文件 .tmp, 写完整后再把旧档案备份成 .bak,
   最后用 rename 一次性替换目标文件。
   这样即使写盘途中断电/程序崩溃, 旧档案也完好无损 —— 容错的关键一步。
   若临时文件或 rename 不可用(只读目录等), 退回直接写目标文件的老办法。 */
int file_save(const char* path, Archive* a)
{
    FileHead h;
    FILE* fp;
    char tmp[96];
    int viaTmp = TRUE;
    if (!path || !a) return FALSE;

    strncpy(tmp, path, sizeof(tmp) - 8);
    tmp[sizeof(tmp) - 8] = 0;
    strcat(tmp, ".tmp");
    fp = fopen(tmp, "wb");
    if (!fp) {                       /* 建不了临时文件: 退回直接写 */
        viaTmp = FALSE;
        fp = fopen(path, "wb");
    }
    if (!fp) return FALSE;

    h.magic[0] = 'C'; h.magic[1] = 'Y'; h.magic[2] = 'J'; h.magic[3] = 'Z';
    h.version = 1;
    h.count   = a->count;
    h.sum     = rec_sum(a->rec, a->count);
    if (fwrite(&h, sizeof(h), 1, fp) != 1) { fclose(fp); if (viaTmp) remove(tmp); return FALSE; }
    if (a->count > 0)
        if (fwrite(a->rec, sizeof(Record), (size_t)a->count, fp) != (size_t)a->count) {
            fclose(fp);
            if (viaTmp) remove(tmp);
            return FALSE;
        }
    fclose(fp);
    if (!viaTmp) return TRUE;

    file_backup(path);               /* 替换前留一份 .bak */
    remove(path);
    if (rename(tmp, path) != 0) {
        /* rename 失败(文件被占用等): 把临时文件内容拷回目标 */
        FILE* in = fopen(tmp, "rb");
        FILE* out = fopen(path, "wb");
        char buf[1024];
        size_t n;
        if (!in || !out) {
            if (in) fclose(in);
            if (out) fclose(out);
            remove(tmp);
            return FALSE;
        }
        while ((n = fread(buf, 1, sizeof(buf), in)) > 0) fwrite(buf, 1, n, out);
        fclose(in);
        fclose(out);
        remove(tmp);
    }
    return TRUE;
}

int file_load(const char* path, Archive* a)
{
    FileHead h;
    FILE* fp;
    int i;
    if (!path || !a) return FALSE;
    fp = fopen(path, "rb");
    if (!fp) return FALSE;
    if (fread(&h, sizeof(h), 1, fp) != 1) { fclose(fp); return FALSE; }
    if (h.magic[0] != 'C' || h.magic[1] != 'Y' || h.magic[2] != 'J' || h.magic[3] != 'Z') {
        fclose(fp);
        return FALSE;                       /* 不是本程序的档案库 */
    }
    if (h.version != 1 || h.count < 0 || h.count > MAX_RECORD) { fclose(fp); return FALSE; }
    memset(a->rec, 0, sizeof(a->rec));
    if (h.count > 0) {
        if (fread(a->rec, sizeof(Record), (size_t)h.count, fp) != (size_t)h.count) {
            fclose(fp);
            return FALSE;
        }
    }
    fclose(fp);
    if (rec_sum(a->rec, h.count) != h.sum) return FALSE;   /* 校验失败: 数据已损坏 */
    a->count = h.count;
    a->used  = 0;
    for (i = 0; i < a->count; i++)
        if (a->rec[i].valid) a->used++;
    strncpy(a->path, path, sizeof(a->path) - 1);
    a->opened = TRUE;
    return TRUE;
}

/* 覆盖前把旧档案备份为 .bak, 防止一次误操作毁掉全部记录 */
int file_backup(const char* path)
{
    char dst[96];
    FILE* in;
    FILE* out;
    char buf[1024];
    size_t n;
    if (!path) return FALSE;
    in = fopen(path, "rb");
    if (!in) return FALSE;
    strncpy(dst, path, sizeof(dst) - 8);
    dst[sizeof(dst) - 8] = 0;
    strcat(dst, ".bak");
    out = fopen(dst, "wb");
    if (!out) { fclose(in); return FALSE; }
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) fwrite(buf, 1, n, out);
    fclose(in);
    fclose(out);
    return TRUE;
}
