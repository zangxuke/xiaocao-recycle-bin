/*
 * 主机报文和门、压机、称重流程。JSON 字段名和命令字保持原协议。
 * 动作计时以 10ms 为一步。
 */
#include "json_seq.h" /* 包含 json_seq.h */
#include "ota_flag.h" /* 包含 ota_flag.h：串口升级标志 */

char g_serialText[17] = {0}; /* 定义 序列号文本，初值为 {0} */
/* 应答设备号和版本。JSON 键名保持协议原样。 */
static uint8_t Pkt_Identity(void) /* 定义函数 Pkt_Identity */
{ /* 进入语句块 */
    cJSON *root = cJSON_CreateObject(); /* 定义 root，创建一个JSON对象 */
    if (root == NULL) /* 若 root 等于 空指针 成立 */
        return 0; /* 返回 0 */
    cJSON_AddItemToObject(root, "o", cJSON_CreateNumber(1001)); /* 向JSON写入字段 o */
    cJSON *data = cJSON_CreateObject(); /* 定义 data，创建一个JSON对象 */
    if (data == NULL) /* 若 data 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    cJSON_AddItemToObject(root, "d", data); /* 向JSON写入字段 d */
    uint8_t len = sizeof(g_profile.serial); /* 定义 len，取该对象的字节数 */
    memcpy(g_serialText, g_profile.serial, len); /* 复制一段内存 */
    g_serialText[len] = '\0'; /* 序列号文本[len] 设为 '\0' */
    cJSON_AddItemToObject(data, "dev_code", cJSON_CreateString(g_serialText)); /* 向JSON写入字段 dev_code */
    cJSON_AddItemToObject(data, "v", cJSON_CreateString(APP_BUILD_TEXT)); /* 向JSON写入字段 v */
    char *msg = cJSON_PrintUnformatted(root); /* 定义 msg，生成紧凑JSON文本 */
    if (msg == NULL) /* 若 msg 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    Com1_Push(msg, strlen(msg)); /* 从串口1发出一帧 */
    Com2_Push(msg, strlen(msg)); /* 从串口2发出一帧并自动切换方向 */
    cJSON_free(msg); /* 释放JSON文本 */
    cJSON_Delete(root); /* 释放JSON树 */
    return 1; /* 返回 1 */
} /* 语句块结束 */

/* 应答门或压机当前动作。 */
static uint8_t Pkt_Motion(uint8_t bin_no, HostMotion_t state) /* 定义函数 Pkt_Motion */
{ /* 进入语句块 */
    cJSON *root = cJSON_CreateObject(); /* 定义 root，创建一个JSON对象 */
    if (root == NULL) /* 若 root 等于 空指针 成立 */
        return 0; /* 返回 0 */
    cJSON_AddItemToObject(root, "r", cJSON_CreateNumber(8001)); /* 向JSON写入字段 r */
    cJSON *data = cJSON_CreateObject(); /* 定义 data，创建一个JSON对象 */
    if (data == NULL) /* 若 data 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    cJSON_AddItemToObject(root, "d", data); /* 向JSON写入字段 d */
    cJSON_AddItemToObject(data, "bin_no", cJSON_CreateNumber(bin_no)); /* 向JSON写入字段 bin_no */
    switch (state) /* 按 state 分路 */
    { /* 进入语句块 */
    case HOST_STOP: /* 这一路的取值是 停止状态 */
        cJSON_AddItemToObject(data, "code", cJSON_CreateNumber(0)); /* 向JSON写入字段 code */
        break; /* 离开当前分支或循环 */
    case HOST_START: /* 这一路的取值是 启动状态 */
        cJSON_AddItemToObject(data, "code", cJSON_CreateNumber(1)); /* 向JSON写入字段 code */
        break; /* 离开当前分支或循环 */
    case HOST_MOVING: /* 这一路的取值是 运动中 */
        cJSON_AddItemToObject(data, "code", cJSON_CreateString("open")); /* 向JSON写入字段 code */
        cJSON_AddItemToObject(data, "scan", cJSON_CreateString("tourist")); /* 向JSON写入字段 scan */
        break; /* 离开当前分支或循环 */
    case HOST_DONE: /* 这一路的取值是 动作完成 */
        cJSON_AddItemToObject(data, "code", cJSON_CreateString("ok")); /* 向JSON写入字段 code */
        break; /* 离开当前分支或循环 */
    case HOST_HOLD: /* 这一路的取值是 防夹保持 */
        cJSON_AddItemToObject(data, "code", cJSON_CreateString("keep")); /* 向JSON写入字段 code */
        break; /* 离开当前分支或循环 */
    case HOST_MANUAL: /* 这一路的取值是 需人工处理 */
        cJSON_AddItemToObject(data, "man", cJSON_CreateNumber(1)); /* 向JSON写入字段 man */
        break; /* 离开当前分支或循环 */
    default: /* 其余取值走这里 */
        cJSON_AddItemToObject(data, "code", cJSON_CreateString("ok")); /* 向JSON写入字段 code */
        break; /* 离开当前分支或循环 */
    } /* 语句块结束 */
    char *msg = cJSON_PrintUnformatted(root); /* 定义 msg，生成紧凑JSON文本 */
    if (msg == NULL) /* 若 msg 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    Com1_Push(msg, strlen(msg)); /* 从串口1发出一帧 */
    Com2_Push(msg, strlen(msg)); /* 从串口2发出一帧并自动切换方向 */
    cJSON_free(msg); /* 释放JSON文本 */
    cJSON_Delete(root); /* 释放JSON树 */
    return 1; /* 返回 1 */
} /* 语句块结束 */

/* 应答满箱、烟感、温度和重量。 */
static uint8_t Pkt_Status(uint8_t fullstate, uint8_t smokestate, float temp, float weight) /* 定义函数 Pkt_Status */
{ /* 进入语句块 */
    cJSON *root = cJSON_CreateObject(); /* 定义 root，创建一个JSON对象 */
    if (root == NULL) /* 若 root 等于 空指针 成立 */
        return 0; /* 返回 0 */
    cJSON_AddItemToObject(root, "o", cJSON_CreateNumber(1601)); /* 向JSON写入字段 o */
    cJSON *data = cJSON_CreateObject(); /* 定义 data，创建一个JSON对象 */
    if (data == NULL) /* 若 data 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    cJSON_AddItemToObject(root, "d", data); /* 向JSON写入字段 d */
    cJSON *array = cJSON_CreateArray(); /* 定义 array，创建一个JSON数组 */
    if (array == NULL) /* 若 array 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    cJSON_AddItemToObject(data, "bin_info", array); /* 向JSON写入字段 bin_info */
    cJSON *bin_item = cJSON_CreateObject(); /* 定义 bin_item，创建一个JSON对象 */
    if (bin_item == NULL) /* 若 bin_item 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    cJSON_AddItemToObject(bin_item, "no", cJSON_CreateNumber(1)); /* 向JSON写入字段 no */
    cJSON_AddItemToObject(bin_item, "full_value", cJSON_CreateNumber(fullstate)); /* 向JSON写入字段 full_value */
    cJSON_AddItemToObject(bin_item, "temp_value", cJSON_CreateNumber(temp)); /* 向JSON写入字段 temp_value */
    cJSON_AddItemToObject(bin_item, "smoke_flag", cJSON_CreateNumber(smokestate)); /* 向JSON写入字段 smoke_flag */
    cJSON_AddItemToObject(bin_item, "weight", cJSON_CreateNumber(weight)); /* 向JSON写入字段 weight */
    cJSON_AddItemToArray(array, bin_item); /* 把节点追加到JSON数组 */
    cJSON_AddStringToObject(data, "lon_lat", "3155.13530,N,11857.11801,E"); /* 向JSON写入字符串字段 lon_lat */
    char *msg = cJSON_PrintUnformatted(root); /* 定义 msg，生成紧凑JSON文本 */
    if (msg == NULL) /* 若 msg 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    Com1_Push(msg, strlen(msg)); /* 从串口1发出一帧 */
    Com2_Push(msg, strlen(msg)); /* 从串口2发出一帧并自动切换方向 */
    cJSON_free(msg); /* 释放JSON文本 */
    cJSON_Delete(root); /* 释放JSON树 */
    return 1; /* 返回 1 */
} /* 语句块结束 */

/* 应答一次称重结果。 */
static uint8_t Pkt_Load(uint16_t g_hostCode, float weight, float weight_z) /* 定义函数 Pkt_Load */
{ /* 进入语句块 */
    cJSON *root = cJSON_CreateObject(); /* 定义 root，创建一个JSON对象 */
    if (root == NULL) /* 若 root 等于 空指针 成立 */
        return 0; /* 返回 0 */
    cJSON_AddItemToObject(root, "o", cJSON_CreateNumber(g_hostCode)); /* 向JSON写入字段 o */
    cJSON *data = cJSON_CreateObject(); /* 定义 data，创建一个JSON对象 */
    if (data == NULL) /* 若 data 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    cJSON_AddItemToObject(root, "d", data); /* 向JSON写入字段 d */
    cJSON *bin_info = cJSON_CreateObject(); /* 定义 bin_info，创建一个JSON对象 */
    if (bin_info == NULL) /* 若 bin_info 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    cJSON_AddItemToObject(data, "bin_info", bin_info); /* 向JSON写入字段 bin_info */
    cJSON_AddItemToObject(bin_info, "no", cJSON_CreateNumber(1)); /* 向JSON写入字段 no */
    cJSON_AddItemToObject(bin_info, "scan", cJSON_CreateString("tourist")); /* 向JSON写入字段 scan */
    cJSON_AddItemToObject(bin_info, "weight", cJSON_CreateNumber(weight)); /* 向JSON写入字段 weight */
    cJSON_AddItemToObject(bin_info, "unit", cJSON_CreateString("kg")); /* 向JSON写入字段 unit */
    if (g_hostCode != 1200 && g_hostCode != 1205) /* 若 数字命令号 不等于 1200 并且 数字命令号 不等于 1205 成立 */
        cJSON_AddItemToObject(bin_info, "weight_z", cJSON_CreateNumber(weight_z)); /* 向JSON写入字段 weight_z */
    char *msg = cJSON_PrintUnformatted(root); /* 定义 msg，生成紧凑JSON文本 */
    if (msg == NULL) /* 若 msg 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    Com1_Push(msg, strlen(msg)); /* 从串口1发出一帧 */
    Com2_Push(msg, strlen(msg)); /* 从串口2发出一帧并自动切换方向 */
    cJSON_free(msg); /* 释放JSON文本 */
    cJSON_Delete(root); /* 释放JSON树 */
    return 1; /* 返回 1 */
} /* 语句块结束 */

/* 应答一条简单结果，数值或字符串由类型决定。 */
static uint8_t Pkt_Plain(void *g_hostCode, HostKind_t type) /* 定义函数 Pkt_Plain */
{ /* 进入语句块 */
    cJSON *root = cJSON_CreateObject(); /* 定义 root，创建一个JSON对象 */
    if (root == NULL) /* 若 root 等于 空指针 成立 */
        return 0; /* 返回 0 */
    if (type == KIND_NUMBER && (*(uint16_t *)g_hostCode == 1802 || *(uint16_t *)g_hostCode == 1804)) /* 若 type 等于 数字应答 并且 (*(uint16_t *)数字命令号 等于 1802 或者 *(uint16_t *)数字命令号 等于 1804) 成立 */
        cJSON_AddItemToObject(root, "o", cJSON_CreateNumber((*(uint16_t *)g_hostCode))); /* 向JSON写入字段 o */
    else if (type == KIND_NUMBER) /* 否则若 type 等于 数字应答 成立 */
        cJSON_AddItemToObject(root, "r", cJSON_CreateNumber((*(uint16_t *)g_hostCode))); /* 向JSON写入字段 r */
    else if (type == KIND_TEXT) /* 否则若 type 等于 文本应答 成立 */
        cJSON_AddItemToObject(root, "r", cJSON_CreateString((char *)g_hostCode)); /* 向JSON写入字段 r */
    char *msg = cJSON_PrintUnformatted(root); /* 定义 msg，生成紧凑JSON文本 */
    if (msg == NULL) /* 若 msg 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    Com1_Push(msg, strlen(msg)); /* 从串口1发出一帧 */
    Com2_Push(msg, strlen(msg)); /* 从串口2发出一帧并自动切换方向 */
    cJSON_free(msg); /* 释放JSON文本 */
    cJSON_Delete(root); /* 释放JSON树 */
    return 1; /* 返回 1 */
} /* 语句块结束 */

/* 应答柜门或参数类结果。 */
static uint8_t Pkt_Door(void *g_hostCode, uint8_t data) /* 定义函数 Pkt_Door */
{ /* 进入语句块 */
    cJSON *root = cJSON_CreateObject(); /* 定义 root，创建一个JSON对象 */
    if (root == NULL) /* 若 root 等于 空指针 成立 */
        return 0; /* 返回 0 */

    cJSON_AddItemToObject(root, "r", cJSON_CreateString((char *)g_hostCode)); /* 向JSON写入字段 r */
    cJSON_AddItemToObject(root, "door", cJSON_CreateNumber(data)); /* 向JSON写入字段 door */
    char *msg = cJSON_PrintUnformatted(root); /* 定义 msg，生成紧凑JSON文本 */
    if (msg == NULL) /* 若 msg 等于 空指针 成立 */
    { /* 进入语句块 */
        cJSON_Delete(root); /* 释放JSON树 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
    Com1_Push(msg, strlen(msg)); /* 从串口1发出一帧 */
    Com2_Push(msg, strlen(msg)); /* 从串口2发出一帧并自动切换方向 */
    cJSON_free(msg); /* 释放JSON文本 */
    cJSON_Delete(root); /* 释放JSON树 */
    return 1; /* 返回 1 */
} /* 语句块结束 */

char *g_hostKeyText = NULL; /* 定义 字符串命令，初值为 空指针 */
uint16_t g_hostCode = 0; /* 定义 数字命令号，初值为 0 */
uint8_t g_scaleSamples = 15; /* 定义 称重采样次数，初值为 15 */
/* 解析一帧 JSON。不是 JSON 时，readflash 用来打印参数。 */
void Pkt_Consume(void) /* 定义函数 Pkt_Consume */
{ /* 进入语句块 */
    cJSON *root = NULL, *object = NULL, *object1 = NULL, *object2 = NULL, *object3 = NULL, *data = NULL; /* 定义 root，初值为 空指针, *object = 空指针, *object1 = 空指针, *object2 = 空指针, *object3 = 空指针, *data = 空指针 */

    if (g_linkARxCount) /* 若 串口1已收字节数 成立 */
    { /* 进入语句块 */
        root = cJSON_Parse((char *)g_linkARx); /* root 取 把接收文本解析成JSON */
        if (root == NULL) /* 若 root 等于 空指针 成立 */
        { /* 进入语句块 */
            if (!strncmp(g_linkARx, "readflash", g_linkARxCount - 2) && g_linkARxCount > 2) /* 若 !strncmp(串口1接收缓冲, "readflash", 串口1已收字节数 - 2) 并且 串口1已收字节数 大于 2 成立 */
                Cfg_Trace(); /* 打印当前参数 */
            return; /* 从当前函数返回 */
        } /* 语句块结束 */
    } /* 语句块结束 */
    else /* 上述条件不成立时 */
    { /* 进入语句块 */
        root = cJSON_Parse((char *)g_linkBRx); /* root 取 把接收文本解析成JSON */
        if (root == NULL) /* 若 root 等于 空指针 成立 */
        { /* 进入语句块 */
            if (!strncmp(g_linkBRx, "readflash", g_linkBRxCount - 2) && g_linkBRxCount > 2) /* 若 !strncmp(串口2接收缓冲, "readflash", 串口2已收字节数 - 2) 并且 串口2已收字节数 大于 2 成立 */
                Cfg_Trace(); /* 打印当前参数 */
            return; /* 从当前函数返回 */
        } /* 语句块结束 */
    } /* 语句块结束 */
    object = cJSON_GetObjectItem(root, "o"); /* object 取 取出JSON字段 o */
    if (cJSON_IsNumber(object)) /* 若 cJSON_IsNumber(object) 成立 */
    { /* 进入语句块 */
        g_hostCode = object->valueint; /* 数字命令号 设为 object 的 valueint */

        if (g_hostCode == 1103) /* 若 数字命令号 等于 1103 成立 */
            Pkt_Identity(); /* 应答设备号和版本 */

        else if (g_hostCode == 8001) /* 否则若 数字命令号 等于 8001 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "bin_no"); /* object1 取 取出JSON字段 bin_no */
                if (cJSON_IsNumber(object1)) /* 若 cJSON_IsNumber(object1) 成立 */
                { /* 进入语句块 */
                    if (object1->valueint == 1) /* 若 object1 的 valueint 等于 1 成立 */
                        g_doorMotion.armed = 1; /* 舱门动作已受理 设为 1 */
                    else if (object1->valueint == 2) /* 否则若 object1 的 valueint 等于 2 成立 */
                        g_pressMotion.armed = 1; /* 压机动作已受理 设为 1 */
                } /* 语句块结束 */
                object2 = cJSON_GetObjectItem(data, "code"); /* object2 取 取出JSON字段 code */
                if (cJSON_IsNumber(object2)) /* 若 cJSON_IsNumber(object2) 成立 */
                { /* 进入语句块 */
                    if (object1->valueint == 1) /* 若 object1 的 valueint 等于 1 成立 */
                    { /* 进入语句块 */
                        g_doorMotion.command = object2->valueint; /* 舱门命令 设为 object2 的 valueint */
                        g_doorMotion.elapsed = 0; /* 舱门已走步数 设为 0 */
                        if (object2->valueint) /* 若 object2 的 valueint 成立 */
                            g_scaleJob = JOB_BASE; /* 当前称重任务 执行 记录开门重量 */
                    } /* 语句块结束 */
                    else if (object1->valueint == 2) /* 否则若 object1 的 valueint 等于 2 成立 */
                    { /* 进入语句块 */
                        g_pressMotion.command = object2->valueint; /* 压机命令 设为 object2 的 valueint */
                        g_pressMotion.elapsed = 0; /* 压机已走步数 设为 0 */
                        Pkt_Motion(object1->valueint, g_pressMotion.command); /* 应答动作状态 */
                    } /* 语句块结束 */
                } /* 语句块结束 */
            } /* 语句块结束 */
        } /* 语句块结束 */

        else if (g_hostCode == 2601) /* 否则若 数字命令号 等于 2601 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "mia"); /* object1 取 取出JSON字段 mia */
                if (cJSON_IsString(object1)) /* 若 cJSON_IsString(object1) 成立 */
                { /* 进入语句块 */
                    g_profile.doorHoldSec = (uint8_t)Txt_Atoi(object1->valuestring); /* 舱门保持秒数 取 把十进制文本转成整数 */
                    Cfg_Commit(); /* 把当前参数保存到Flash */
                } /* 语句块结束 */
            } /* 语句块结束 */
            Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (g_hostCode == 1900) /* 否则若 数字命令号 等于 1900 成立 */
        { /* 进入语句块 */
            g_scaleJob = JOB_ZERO; /* 当前称重任务 执行 校准零点 */
        } /* 语句块结束 */

        else if (g_hostCode == 1901) /* 否则若 数字命令号 等于 1901 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "fix"); /* object1 取 取出JSON字段 fix */
                if (cJSON_IsString(object1)) /* 若 cJSON_IsString(object1) 成立 */
                    g_spanLoad = (float)Txt_Atoi(object1->valuestring); /* 标定砝码重量 取 把十进制文本转成整数 */
            } /* 语句块结束 */
            g_scaleJob = JOB_SPAN; /* 当前称重任务 执行 校准量程 */
        } /* 语句块结束 */

        else if (g_hostCode == 1921) /* 否则若 数字命令号 等于 1921 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "fix"); /* object1 取 取出JSON字段 fix */
                if (cJSON_IsString(object1)) /* 若 cJSON_IsString(object1) 成立 */
                { /* 进入语句块 */
                    g_profile.minGrams = (uint8_t)Txt_Atoi(object1->valuestring); /* 最小有效克数 取 把十进制文本转成整数 */
                    Cfg_Commit(); /* 把当前参数保存到Flash */
                } /* 语句块结束 */
            } /* 语句块结束 */
            Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (g_hostCode == 1401) /* 否则若 数字命令号 等于 1401 成立 */
        { /* 进入语句块 */
            g_scaleJob = JOB_TARE; /* 当前称重任务 执行 去皮 */
        } /* 语句块结束 */

        else if (g_hostCode == 4001 || g_hostCode == 4011) /* 否则若 数字命令号 等于 4001 或者 数字命令号 等于 4011 成立 */
        { /* 进入语句块 */
            Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (g_hostCode == 4000) /* 否则若 数字命令号 等于 4000 成立 */
        { /* 进入语句块 */
            Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
            Pkt_Load(1205, 0, 0); /* 应答称重结果 */
        } /* 语句块结束 */

        else if (g_hostCode == 4010) /* 否则若 数字命令号 等于 4010 成立 */
        { /* 进入语句块 */
            g_hostCode = g_hostCode + 1; /* 数字命令号 设为 数字命令号 + 1 */
            Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
            Pkt_Load(1205, 0, 0); /* 应答称重结果 */
        } /* 语句块结束 */

        else if (g_hostCode == 1731) /* 否则若 数字命令号 等于 1731 成立 */
        { /* 进入语句块 */
            g_scaleSamples = 15; /* 称重采样次数 设为 15 */
            Lamp_Close; /* 执行 灯打开 */
            Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (g_hostCode == 1730) /* 否则若 数字命令号 等于 1730 成立 */
        { /* 进入语句块 */
            g_scaleSamples = 4; /* 称重采样次数 设为 4 */
            Lamp_Open; /* 执行 灯关闭 */
            Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (g_hostCode == 1702) /* 否则若 数字命令号 等于 1702 成立 */
        { /* 进入语句块 */
            g_lockPulseAsk = 1; /* 请求开锁 设为 1 */
            Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
        } /* 语句块结束 */
    } /* 语句块结束 */
    else if (cJSON_IsString(object)) /* 否则若 cJSON_IsString(object) 成立 */
    { /* 进入语句块 */
        g_hostKeyText = object->valuestring; /* 字符串命令 设为 object 的 valuestring */

        if (!strcmp(g_hostKeyText, "c003")) /* 若 !strcmp(字符串命令, "c003") 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "yun"); /* object1 取 取出JSON字段 yun */
                if (cJSON_IsString(object1)) /* 若 cJSON_IsString(object1) 成立 */
                { /* 进入语句块 */
                    uint8_t temp = (uint8_t)(Txt_Atoi(object1->valuestring) * 0.1); /* 定义 temp，初值为 (uint8_t)(Txt_Atoi(object1 的 valuestring) * 0.1) */
                    if (temp > 10) /* 若 temp 大于 10 成立 */
                        temp = 10; /* temp 设为 10 */
                    Cfg_Commit(); /* 把当前参数保存到Flash */
                } /* 语句块结束 */
            } /* 语句块结束 */
            Pkt_Plain("c003", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "t001")) /* 否则若 !strcmp(字符串命令, "t001") 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "yun"); /* object1 取 取出JSON字段 yun */
                if (cJSON_IsString(object1)) /* 若 cJSON_IsString(object1) 成立 */
                { /* 进入语句块 */
                    g_profile.doorRunSec = (uint8_t)(Txt_Atoi(object1->valuestring) * 0.1); /* 舱门运行秒数 设为 (uint8_t)(Txt_Atoi(object1 的 valuestring) * 0.1) */
                    Cfg_Commit(); /* 把当前参数保存到Flash */
                } /* 语句块结束 */
            } /* 语句块结束 */
            Pkt_Plain("t001", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "t002")) /* 否则若 !strcmp(字符串命令, "t002") 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "yun"); /* object1 取 取出JSON字段 yun */
                if (cJSON_IsString(object1)) /* 若 cJSON_IsString(object1) 成立 */
                { /* 进入语句块 */
                    uint8_t temp = (uint8_t)(Txt_Atoi(object1->valuestring) * 0.1); /* 定义 temp，初值为 (uint8_t)(Txt_Atoi(object1 的 valuestring) * 0.1) */
                    if (temp > 20) /* 若 temp 大于 20 成立 */
                        temp = 20; /* temp 设为 20 */
                    g_profile.pressRunSec = temp; /* 压机运行秒数 设为 temp */
                    Cfg_Commit(); /* 把当前参数保存到Flash */
                } /* 语句块结束 */
            } /* 语句块结束 */
            Pkt_Plain("t002", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "S002")) /* 否则若 !strcmp(字符串命令, "S002") 成立 */
        { /* 进入语句块 */
            g_scaleJob = JOB_QUERY; /* 当前称重任务 执行 查询重量 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "m001")) /* 否则若 !strcmp(字符串命令, "m001") 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "typ"); /* object1 取 取出JSON字段 typ */
                if (cJSON_IsString(object1)) /* 若 cJSON_IsString(object1) 成立 */
                { /* 进入语句块 */
                    g_profile.fullDetectEn = (uint8_t)Txt_Atoi(object1->valuestring); /* 满箱检测开关 取 把十进制文本转成整数 */
                    Cfg_Commit(); /* 把当前参数保存到Flash */
                } /* 语句块结束 */
            } /* 语句块结束 */
            Pkt_Plain("m001", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "c010")) /* 否则若 !strcmp(字符串命令, "c010") 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "typ"); /* object1 取 取出JSON字段 typ */
            } /* 语句块结束 */
            Pkt_Plain("c010", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "c004")) /* 否则若 !strcmp(字符串命令, "c004") 成立 */
        { /* 进入语句块 */
            Cfg_Factory(); /* 恢复出厂参数并保存 */
            Pkt_Plain("c004", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "u001")) /* 否则若 !strcmp(字符串命令, "u001") 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "time"); /* object1 取 取出JSON字段 time */
                if (cJSON_IsNumber(object1)) /* 若 cJSON_IsNumber(object1) 成立 */
                { /* 进入语句块 */
                    g_clockWriteValue = (uint32_t)object1->valueint; /* 待写入的Unix秒 设为 (uint32_t)object1 的 valueint */
                    g_clockWriteAsk = 1; /* 请求写入时钟 设为 1 */
                } /* 语句块结束 */
            } /* 语句块结束 */
            Pkt_Plain("u001", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "u002")) /* 否则若 !strcmp(字符串命令, "u002") 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "enable"); /* object1 取 取出JSON字段 enable */
                if (cJSON_IsNumber(object1)) /* 若 cJSON_IsNumber(object1) 成立 */
                    g_profile.railEnable = (uint8_t)object1->valueint; /* 定时断电开关 设为 (uint8_t)object1 的 valueint */
                object2 = cJSON_GetObjectItem(data, "hour"); /* object2 取 取出JSON字段 hour */
                if (cJSON_IsNumber(object2)) /* 若 cJSON_IsNumber(object2) 成立 */
                { /* 进入语句块 */
                    uint8_t temp1 = (uint8_t)object2->valueint; /* 定义 temp1，初值为 (uint8_t)object2 的 valueint */
                    if (temp1 >= 24) /* 若 temp1 不小于 24 成立 */
                        temp1 = 0; /* temp1 设为 0 */
                    g_profile.railHour = temp1; /* 断电小时 设为 temp1 */
                } /* 语句块结束 */
                object3 = cJSON_GetObjectItem(data, "min"); /* object3 取 取出JSON字段 min */
                if (cJSON_IsNumber(object3)) /* 若 cJSON_IsNumber(object3) 成立 */
                { /* 进入语句块 */
                    uint8_t temp2 = (uint8_t)object3->valueint; /* 定义 temp2，初值为 (uint8_t)object3 的 valueint */
                    if (temp2 >= 60) /* 若 temp2 不小于 60 成立 */
                        temp2 = 0; /* temp2 设为 0 */
                    g_profile.railMinute = temp2; /* 断电分钟 设为 temp2 */
                } /* 语句块结束 */
                Rtc_Daily(); /* 按设定时刻武装下一次闹钟 */
                Cfg_Commit(); /* 把当前参数保存到Flash */
            } /* 语句块结束 */
            Pkt_Plain("u002", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "u003")) /* 否则若 !strcmp(字符串命令, "u003") 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "reach"); /* object1 取 取出JSON字段 reach */
                if (cJSON_IsNumber(object1)) /* 若 cJSON_IsNumber(object1) 成立 */
                { /* 进入语句块 */
                    int8_t temp1 = (int8_t)object1->valueint; /* 定义 temp1，初值为 (int8_t)object1 的 valueint */
                    if (temp1 >= 22) /* 若 temp1 不小于 22 成立 */
                        temp1 = 22; /* temp1 设为 22 */
                    g_profile.pressLimitPos = temp1; /* 压机正向电流上限 设为 temp1 */
                } /* 语句块结束 */
                object2 = cJSON_GetObjectItem(data, "back"); /* object2 取 取出JSON字段 back */
                if (cJSON_IsNumber(object2)) /* 若 cJSON_IsNumber(object2) 成立 */
                { /* 进入语句块 */
                    int8_t temp2 = (int8_t)object2->valueint; /* 定义 temp2，初值为 (int8_t)object2 的 valueint */
                    if (temp2 >= 22) /* 若 temp2 不小于 22 成立 */
                        temp2 = 22; /* temp2 设为 22 */
                    g_profile.pressLimitNeg = -temp2; /* 压机反向电流上限 设为 -temp2 */
                } /* 语句块结束 */
                Cfg_Commit(); /* 把当前参数保存到Flash */
            } /* 语句块结束 */
            Pkt_Plain("u003", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "u004")) /* 否则若 !strcmp(字符串命令, "u004") 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "chose"); /* object1 取 取出JSON字段 chose */
                if (cJSON_IsNumber(object1)) /* 若 cJSON_IsNumber(object1) 成立 */
                { /* 进入语句块 */
                    int8_t temp1 = (int8_t)object1->valueint; /* 定义 temp1，初值为 (int8_t)object1 的 valueint */
                    if (temp1 >= 6) /* 若 temp1 不小于 6 成立 */
                        temp1 = 6; /* temp1 设为 6 */
                    g_profile.doorLimitPos = temp1; /* 舱门正向电流上限 设为 temp1 */
                } /* 语句块结束 */
                object2 = cJSON_GetObjectItem(data, "open"); /* object2 取 取出JSON字段 open */
                if (cJSON_IsNumber(object2)) /* 若 cJSON_IsNumber(object2) 成立 */
                { /* 进入语句块 */
                    int8_t temp2 = (int8_t)object2->valueint; /* 定义 temp2，初值为 (int8_t)object2 的 valueint */
                    if (temp2 >= 6) /* 若 temp2 不小于 6 成立 */
                        temp2 = 6; /* temp2 设为 6 */
                    g_profile.doorLimitNeg = -temp2; /* 舱门反向电流上限 设为 -temp2 */
                } /* 语句块结束 */
                Cfg_Commit(); /* 把当前参数保存到Flash */
            } /* 语句块结束 */
            Pkt_Plain("u004", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "u005")) /* 否则若 !strcmp(字符串命令, "u005") 成立 */
        { /* 进入语句块 */
            data = cJSON_GetObjectItem(root, "d"); /* data 取 取出JSON字段 d */
            if (cJSON_IsObject(data)) /* 若 cJSON_IsObject(data) 成立 */
            { /* 进入语句块 */
                object1 = cJSON_GetObjectItem(data, "enable"); /* object1 取 取出JSON字段 enable */
                if (cJSON_IsNumber(object1)) /* 若 cJSON_IsNumber(object1) 成立 */
                    g_profile.pressReturnEn = (uint8_t)object1->valueint; /* 压机回位开关 设为 (uint8_t)object1 的 valueint */
                object2 = cJSON_GetObjectItem(data, "time"); /* object2 取 取出JSON字段 time */
                if (cJSON_IsNumber(object2)) /* 若 cJSON_IsNumber(object2) 成立 */
                    g_profile.pressReturnSec = (uint32_t)object2->valueint; /* 压机回位秒数 设为 (uint32_t)object2 的 valueint */
                Cfg_Commit(); /* 把当前参数保存到Flash */
            } /* 语句块结束 */
            Pkt_Plain("u005", KIND_TEXT); /* 应答一条简单结果 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "u006")) /* 否则若 !strcmp(字符串命令, "u006") 成立 */
        { /* 进入语句块 */
            Pkt_Plain("u006", KIND_TEXT); /* 应答一条简单结果 */
            Busy_Us(100 * 1000); /* 忙等指定微秒 */
            __disable_irq(); /* 关闭全部可屏蔽中断 */
            NVIC_SystemReset(); /* 请求芯片软复位 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "u007")) /* 否则若 !strcmp(字符串命令, "u007") 成立 */
        { /* 进入语句块 */
            Pkt_Door("u007", g_inputs.cabinetOpen); /* 应答柜门状态 */
        } /* 语句块结束 */

        else if (!strcmp(g_hostKeyText, "u900")) /* 否则若 !strcmp(字符串命令, "u900") 成立 */
        { /* 进入语句块 */
            Ota_FlagSet(); /* 先落升级标志，复位后由 Bootloader 接管串口 */
            Pkt_Plain("u900", KIND_TEXT); /* 应答一条简单结果 */
            Busy_Us(100 * 1000); /* 等应答发完，否则复位会把最后一个字节截断 */
            __disable_irq(); /* 关闭全部可屏蔽中断 */
            NVIC_SystemReset(); /* 请求芯片软复位 */
        } /* 语句块结束 */
    } /* 语句块结束 */
    cJSON_Delete(root); /* 释放JSON树 */
} /* 语句块结束 */

MotionSlot_t g_doorMotion; /* 定义 舱门动作槽 */
/* 舱门时序。防夹会反向；过流或到位也会停机。 */
void Seq_DoorCycle(void) /* 定义函数 Seq_DoorCycle */
{ /* 进入语句块 */
    uint8_t RetFlag = 0; /* 定义 RetFlag，初值为 0 */
    static uint16_t pinchElapsed = 0, pinchHoldElapsed = 0, pinchRetryElapsed = 0, pinchTrips = 0, pinchWeighDelay = 0; /* 定义 pinchElapsed，初值为 0, pinchHoldElapsed = 0, pinchRetryElapsed = 0, pinchTrips = 0, pinchWeighDelay = 0 */

    uint8_t pinchNow = GPIO_ReadInputDataBit(PINCH_PORT, PINCH_PIN); /* 定义 pinchNow，读取引脚电平 */

    if (pinchNow && g_doorDirection == DIR_FORWARD) /* 若 pinchNow 并且 舱门当前方向 等于 正转 成立 */
    { /* 进入语句块 */
        pinchElapsed++; /* 更新 pinchElapsed */
        Drv_Door(DIR_REVERSE); /* 驱动舱门电机 */
        Pkt_Motion(1, HOST_HOLD); /* 应答动作状态 */
        pinchTrips++; /* 更新 pinchTrips */
        if (pinchTrips == 4) /* 若 pinchTrips 等于 4 成立 */
            pinchWeighDelay++; /* 更新 pinchWeighDelay */
    } /* 语句块结束 */
    if (pinchWeighDelay && pinchWeighDelay <= 300) /* 若 pinchWeighDelay 并且 pinchWeighDelay 不大于 300 成立 */
        pinchWeighDelay++; /* 更新 pinchWeighDelay */
    if (pinchWeighDelay >= 200) /* 若 pinchWeighDelay 不小于 200 成立 */
    { /* 进入语句块 */
        g_scaleJob = JOB_DROP; /* 当前称重任务 执行 投放称重 */
        pinchWeighDelay = 0; /* pinchWeighDelay 设为 0 */
    } /* 语句块结束 */
    if (pinchElapsed) /* 若 pinchElapsed 成立 */
        pinchElapsed++; /* 更新 pinchElapsed */
    if (pinchElapsed == 100 * g_profile.doorRunSec) /* 若 pinchElapsed 等于 100 * 舱门运行秒数 成立 */
    { /* 进入语句块 */
        Drv_Door(DIR_STOP); /* 驱动舱门电机 */
        Pkt_Motion(1, HOST_DONE); /* 应答动作状态 */
        RetFlag = 1; /* RetFlag 设为 1 */
        pinchElapsed = 0; /* pinchElapsed 设为 0 */
        pinchHoldElapsed++; /* 更新 pinchHoldElapsed */
    } /* 语句块结束 */
    if (pinchHoldElapsed) /* 若 pinchHoldElapsed 成立 */
        pinchHoldElapsed++; /* 更新 pinchHoldElapsed */
    if (pinchHoldElapsed == 30000) /* 若 pinchHoldElapsed 等于 30000 成立 */
    { /* 进入语句块 */
        pinchHoldElapsed = 0; /* pinchHoldElapsed 设为 0 */
        pinchRetryElapsed++; /* 更新 pinchRetryElapsed */
        Drv_Door(DIR_FORWARD); /* 驱动舱门电机 */
    } /* 语句块结束 */
    if (pinchRetryElapsed) /* 若 pinchRetryElapsed 成立 */
        pinchRetryElapsed++; /* 更新 pinchRetryElapsed */
    if (pinchRetryElapsed == 100 * g_profile.doorRunSec) /* 若 pinchRetryElapsed 等于 100 * 舱门运行秒数 成立 */
    { /* 进入语句块 */
        Drv_Door(DIR_STOP); /* 驱动舱门电机 */
        RetFlag = 1; /* RetFlag 设为 1 */
        pinchRetryElapsed = 0; /* pinchRetryElapsed 设为 0 */
    } /* 语句块结束 */
    if ((!pinchNow && g_senseFiltered.doorAmp >= g_profile.doorLimitPos) || g_senseFiltered.doorAmp <= g_profile.doorLimitNeg) /* 若 (!pinchNow 并且 滤波后的门电流 不小于 舱门正向电流上限) 或者 滤波后的门电流 不大于 舱门反向电流上限 成立 */
    { /* 进入语句块 */
        Drv_Door(DIR_STOP); /* 驱动舱门电机 */
        RetFlag = 1; /* RetFlag 设为 1 */
    } /* 语句块结束 */
    if (RetFlag || pinchElapsed) /* 若 RetFlag 或者 pinchElapsed 成立 */
    { /* 进入语句块 */
        g_doorMotion.armed = 0; /* 舱门动作已受理 设为 0 */
        g_doorMotion.elapsed = 0; /* 舱门已走步数 设为 0 */
        return; /* 从当前函数返回 */
    } /* 语句块结束 */


    if (g_doorMotion.armed) /* 若 舱门动作已受理 成立 */
    { /* 进入语句块 */
        g_doorMotion.elapsed++; /* 更新 舱门已走步数 */
        if (g_doorMotion.command) /* 若 舱门命令 成立 */
        { /* 进入语句块 */
            if (g_doorMotion.elapsed == 2) /* 若 舱门已走步数 等于 2 成立 */
            { /* 进入语句块 */
                if (g_inputs.full) /* 若 满箱 成立 */
                { /* 进入语句块 */
                    if (g_profile.fullDetectEn) /* 若 满箱检测开关 成立 */
                    { /* 进入语句块 */
                        Pkt_Motion(1, HOST_MANUAL); /* 应答动作状态 */
                        g_doorMotion.armed = 0; /* 舱门动作已受理 设为 0 */
                        g_doorMotion.elapsed = 0; /* 舱门已走步数 设为 0 */
                    } /* 语句块结束 */
                } /* 语句块结束 */
                if (!g_profile.fullDetectEn) /* 若 !满箱检测开关 成立 */
                    Pkt_Motion(1, 1); /* 应答动作状态 */
            } /* 语句块结束 */
            else if (g_doorMotion.elapsed == 3) /* 否则若 舱门已走步数 等于 3 成立 */
            { /* 进入语句块 */
                if (!g_profile.fullDetectEn) /* 若 !满箱检测开关 成立 */
                { /* 进入语句块 */
                    Pkt_Motion(1, HOST_MOVING); /* 应答动作状态 */
                    Drv_Door(DIR_REVERSE); /* 驱动舱门电机 */
                } /* 语句块结束 */
            } /* 语句块结束 */
            else if (g_doorMotion.elapsed == 100 * g_profile.doorRunSec) /* 否则若 舱门已走步数 等于 100 * 舱门运行秒数 成立 */
            { /* 进入语句块 */
                Drv_Door(DIR_STOP); /* 驱动舱门电机 */
                Pkt_Motion(1, HOST_DONE); /* 应答动作状态 */
            } /* 语句块结束 */
            else if (g_doorMotion.elapsed == 100 * (g_profile.doorRunSec + g_profile.doorHoldSec)) /* 否则若 舱门已走步数 等于 100 * (舱门运行秒数 + 舱门保持秒数) 成立 */
            { /* 进入语句块 */
                Drv_Door(DIR_FORWARD); /* 驱动舱门电机 */
                Pkt_Motion(1, HOST_STOP); /* 应答动作状态 */
            } /* 语句块结束 */
            else if (g_doorMotion.elapsed == 100 * (2 * g_profile.doorRunSec + g_profile.doorHoldSec) - 5) /* 否则若 舱门已走步数 等于 100 * (2 * 舱门运行秒数 + 舱门保持秒数) - 5 成立 */
                g_scaleJob = JOB_DROP; /* 当前称重任务 执行 投放称重 */
            else if (g_doorMotion.elapsed == 100 * (2 * g_profile.doorRunSec + g_profile.doorHoldSec)) /* 否则若 舱门已走步数 等于 100 * (2 * 舱门运行秒数 + 舱门保持秒数) 成立 */
            { /* 进入语句块 */
                Drv_Door(DIR_STOP); /* 驱动舱门电机 */
                pinchTrips = 0; /* pinchTrips 设为 0 */
            } /* 语句块结束 */
            else if (g_doorMotion.elapsed >= 100 * (2 * g_profile.doorRunSec + g_profile.doorHoldSec + 6)) /* 否则若 舱门已走步数 不小于 100 * (2 * 舱门运行秒数 + 舱门保持秒数 + 6) 成立 */
            { /* 进入语句块 */
                Lamp_Open; /* 执行 灯关闭 */
                g_doorMotion.armed = 0; /* 舱门动作已受理 设为 0 */
                g_doorMotion.elapsed = 0; /* 舱门已走步数 设为 0 */
                pinchHoldElapsed = 0; /* pinchHoldElapsed 设为 0 */
                pinchRetryElapsed = 0; /* pinchRetryElapsed 设为 0 */
            } /* 语句块结束 */
        } /* 语句块结束 */
        else /* 上述条件不成立时 */
        { /* 进入语句块 */
            if (g_doorMotion.elapsed == 2) /* 若 舱门已走步数 等于 2 成立 */
            { /* 进入语句块 */
                Pkt_Motion(1, 0); /* 应答动作状态 */
                Drv_Door(DIR_FORWARD); /* 驱动舱门电机 */
            } /* 语句块结束 */
            else if (g_doorMotion.elapsed == 100 * g_profile.doorRunSec - 5) /* 否则若 舱门已走步数 等于 100 * 舱门运行秒数 - 5 成立 */
                g_scaleJob = JOB_DROP; /* 当前称重任务 执行 投放称重 */
            else if (g_doorMotion.elapsed == 100 * g_profile.doorRunSec) /* 否则若 舱门已走步数 等于 100 * 舱门运行秒数 成立 */
            { /* 进入语句块 */
                Drv_Door(DIR_STOP); /* 驱动舱门电机 */
                pinchTrips = 0; /* pinchTrips 设为 0 */
            } /* 语句块结束 */
            else if (g_doorMotion.elapsed == 100 * (g_profile.doorRunSec + 6)) /* 否则若 舱门已走步数 等于 100 * (舱门运行秒数 + 6) 成立 */
            { /* 进入语句块 */
                Lamp_Open; /* 执行 灯关闭 */
                g_doorMotion.armed = 0; /* 舱门动作已受理 设为 0 */
                g_doorMotion.elapsed = 0; /* 舱门已走步数 设为 0 */
                pinchHoldElapsed = 0; /* pinchHoldElapsed 设为 0 */
                pinchRetryElapsed = 0; /* pinchRetryElapsed 设为 0 */
            } /* 语句块结束 */
        } /* 语句块结束 */
    } /* 语句块结束 */
} /* 语句块结束 */

MotionSlot_t g_pressMotion; /* 定义 压机动作槽 */
static uint8_t g_pressWasRun = 0; /* 定义 压机曾经运行，初值为 0 */
/* 压机时序。到位、过流或回收键松开都会停机。 */
void Seq_PressCycle(void) /* 定义函数 Seq_PressCycle */
{ /* 进入语句块 */
    uint8_t RetFlag = 0; /* 定义 RetFlag，初值为 0 */
    static uint8_t recycleWasHeld = 0, recycleBlankTicks = 0; /* 定义 recycleWasHeld，初值为 0, recycleBlankTicks = 0 */

    if (recycleBlankTicks) /* 若 recycleBlankTicks 成立 */
        recycleBlankTicks--; /* 更新 recycleBlankTicks */
    if (g_inputs.recycleHeld && !g_inputs.pressEnd && !recycleBlankTicks) /* 若 回收键 并且 !压机终点 并且 !recycleBlankTicks 成立 */
    { /* 进入语句块 */
        Drv_Press(DIR_REVERSE); /* 驱动压机电机 */
        RetFlag = 1; /* RetFlag 设为 1 */
    } /* 语句块结束 */
    else if (recycleWasHeld && !g_inputs.recycleHeld) /* 否则若 recycleWasHeld 并且 !回收键 成立 */
    { /* 进入语句块 */
        Drv_Press(DIR_STOP); /* 驱动压机电机 */
        RetFlag = 1; /* RetFlag 设为 1 */
    } /* 语句块结束 */
    recycleWasHeld = g_inputs.recycleHeld; /* recycleWasHeld 执行 回收键 */
    if ((g_inputs.pressHome && g_pressDirection == DIR_FORWARD) || (g_inputs.pressEnd && g_pressDirection == DIR_REVERSE)) /* 若 (压机原点 并且 压机当前方向 等于 正转) 或者 (压机终点 并且 压机当前方向 等于 反转) 成立 */
    { /* 进入语句块 */
        Drv_Press(DIR_STOP); /* 驱动压机电机 */
        RetFlag = 1; /* RetFlag 设为 1 */
        if (g_inputs.pressHome) /* 若 压机原点 成立 */
            Pkt_Motion(2, HOST_DONE); /* 应答动作状态 */
        if (g_inputs.pressEnd && g_inputs.recycleHeld) /* 若 压机终点 并且 回收键 成立 */
            recycleBlankTicks = 100; /* recycleBlankTicks 设为 100 */
    } /* 语句块结束 */
    if (g_inputs.pressEnd) /* 若 压机终点 成立 */
    { /* 进入语句块 */
        g_pressAtHome = 1; /* 压机停在终点 设为 1 */
        g_fullDetectArm = 1; /* 满箱检测允许 设为 1 */
    } /* 语句块结束 */
    float pressPosLimitNow = 0, pressNegLimitNow = 0; /* 定义 pressPosLimitNow，初值为 0, pressNegLimitNow = 0 */
    if (g_pressMotion.command && g_pressMotion.elapsed >= 2 && g_pressMotion.elapsed <= 150) /* 若 压机命令 并且 压机已走步数 不小于 2 并且 压机已走步数 不大于 150 成立 */
        pressPosLimitNow = (float)g_profile.pressLimitPos * 1.5; /* pressPosLimitNow 设为 (float)压机正向电流上限 * 1.5 */
    else /* 上述条件不成立时 */
        pressPosLimitNow = (float)g_profile.pressLimitPos; /* pressPosLimitNow 设为 (float)压机正向电流上限 */
    if (!g_pressMotion.command && g_pressMotion.elapsed >= 2 && g_pressMotion.elapsed <= 150) /* 若 !压机命令 并且 压机已走步数 不小于 2 并且 压机已走步数 不大于 150 成立 */
        pressNegLimitNow = (float)g_profile.pressLimitNeg; /* pressNegLimitNow 设为 (float)压机反向电流上限 */
    else /* 上述条件不成立时 */
        pressNegLimitNow = (float)g_profile.pressLimitNeg; /* pressNegLimitNow 设为 (float)压机反向电流上限 */
    if (g_senseFiltered.pressAmp >= pressPosLimitNow || g_senseFiltered.pressAmp <= pressNegLimitNow) /* 若 滤波后的压机电流 不小于 pressPosLimitNow 或者 滤波后的压机电流 不大于 pressNegLimitNow 成立 */
    { /* 进入语句块 */
        Drv_Press(DIR_STOP); /* 驱动压机电机 */
        RetFlag = 1; /* RetFlag 设为 1 */
    } /* 语句块结束 */
    if (RetFlag) /* 若 RetFlag 成立 */
    { /* 进入语句块 */
        g_pressMotion.armed = 0; /* 压机动作已受理 设为 0 */
        g_pressMotion.elapsed = 0; /* 压机已走步数 设为 0 */
        return; /* 从当前函数返回 */
    } /* 语句块结束 */

    Drv_PressHome(); /* 到时自动把压机收回 */


    if (g_pressMotion.armed) /* 若 压机动作已受理 成立 */
    { /* 进入语句块 */
        g_pressMotion.elapsed++; /* 更新 压机已走步数 */
        if (g_pressMotion.command) /* 若 压机命令 成立 */
        { /* 进入语句块 */
            if (g_pressMotion.elapsed == 2) /* 若 压机已走步数 等于 2 成立 */
            { /* 进入语句块 */
                Lamp_Close; /* 执行 灯打开 */
                Drv_Press(DIR_FORWARD); /* 驱动压机电机 */
                Pkt_Motion(2, HOST_MOVING); /* 应答动作状态 */
                g_pressWasRun = 1; /* 压机曾经运行 设为 1 */
            } /* 语句块结束 */
            else if (g_pressMotion.elapsed == 100 * g_profile.pressRunSec) /* 否则若 压机已走步数 等于 100 * 压机运行秒数 成立 */
            { /* 进入语句块 */
                Drv_Press(DIR_STOP); /* 驱动压机电机 */
                Pkt_Motion(2, HOST_DONE); /* 应答动作状态 */
            } /* 语句块结束 */
            else if (g_pressMotion.elapsed >= 100 * (g_profile.pressRunSec + 15)) /* 否则若 压机已走步数 不小于 100 * (压机运行秒数 + 15) 成立 */
            { /* 进入语句块 */
                Lamp_Open; /* 执行 灯关闭 */
                g_pressMotion.armed = 0; /* 压机动作已受理 设为 0 */
                g_pressMotion.elapsed = 0; /* 压机已走步数 设为 0 */
            } /* 语句块结束 */
        } /* 语句块结束 */
        else /* 上述条件不成立时 */
        { /* 进入语句块 */
            if (g_pressMotion.elapsed == 2) /* 若 压机已走步数 等于 2 成立 */
            { /* 进入语句块 */
                Drv_Press(DIR_REVERSE); /* 驱动压机电机 */
                Pkt_Motion(2, HOST_STOP); /* 应答动作状态 */
            } /* 语句块结束 */
            else if (g_pressMotion.elapsed == 100 * g_profile.pressRunSec) /* 否则若 压机已走步数 等于 100 * 压机运行秒数 成立 */
            { /* 进入语句块 */
                Drv_Press(DIR_STOP); /* 驱动压机电机 */
                g_pressAtHome = 1; /* 压机停在终点 设为 1 */
                g_fullDetectArm = 1; /* 满箱检测允许 设为 1 */
            } /* 语句块结束 */
            else if (g_pressMotion.elapsed >= 100 * (g_profile.pressRunSec + 15)) /* 否则若 压机已走步数 不小于 100 * (压机运行秒数 + 15) 成立 */
            { /* 进入语句块 */
                Lamp_Open; /* 执行 灯关闭 */
                g_pressMotion.armed = 0; /* 压机动作已受理 设为 0 */
                g_pressMotion.elapsed = 0; /* 压机已走步数 设为 0 */
            } /* 语句块结束 */
        } /* 语句块结束 */
    } /* 语句块结束 */
} /* 语句块结束 */

float g_openLoad = 0; /* 定义 开门时重量，初值为 0 */
float g_spanLoad = 0; /* 定义 标定砝码重量，初值为 0 */
float g_lastReportedLoad = 0; /* 定义 上次上报重量，初值为 0 */
uint8_t g_scaleJob = JOB_IDLE; /* 定义 当前称重任务，初值为 称重空闲 */
uint8_t g_prevScaleJob = JOB_IDLE; /* 定义 上一次称重任务，初值为 称重空闲 */
/* 执行零点、标定、去皮或读数。一次只做一个任务。 */
void Seq_Weigh(void) /* 定义函数 Seq_Weigh */
{ /* 进入语句块 */
    if (g_scaleJob == JOB_ZERO) /* 若 当前称重任务 等于 校准零点 成立 */
    { /* 进入语句块 */
        if (Hx_Zero()) /* 若 Hx_Zero() 成立 */
        { /* 进入语句块 */
            g_scaleJob = JOB_IDLE; /* 当前称重任务 执行 称重空闲 */
            g_hostCode = 1900; /* 数字命令号 设为 1900 */
            Cfg_Commit(); /* 把当前参数保存到Flash */
            Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
        } /* 语句块结束 */
    } /* 语句块结束 */
    else if (g_scaleJob == JOB_SPAN) /* 否则若 当前称重任务 等于 校准量程 成立 */
    { /* 进入语句块 */
        if (Hx_Span(g_spanLoad)) /* 若 Hx_Span(标定砝码重量) 成立 */
        { /* 进入语句块 */
            g_scaleJob = JOB_IDLE; /* 当前称重任务 执行 称重空闲 */
            g_hostCode = 1901; /* 数字命令号 设为 1901 */
            Cfg_Commit(); /* 把当前参数保存到Flash */
            Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
        } /* 语句块结束 */
    } /* 语句块结束 */
    else if ((g_scaleJob == JOB_QUERY && g_prevScaleJob == JOB_DROP) || (g_scaleJob == JOB_QUERY && g_pressWasRun)) /* 否则若 (当前称重任务 等于 查询重量 并且 上一次称重任务 等于 投放称重) 或者 (当前称重任务 等于 查询重量 并且 压机曾经运行) 成立 */
    { /* 进入语句块 */
        Pkt_Status(g_inputs.full, 0, 0, g_lastReportedLoad); /* 应答满箱、烟感和重量 */
        g_scaleJob = JOB_IDLE; /* 当前称重任务 执行 称重空闲 */
        g_prevScaleJob = JOB_IDLE; /* 上一次称重任务 执行 称重空闲 */
        if (g_pressWasRun) /* 若 压机曾经运行 成立 */
            g_pressWasRun = 0; /* 压机曾经运行 设为 0 */
    } /* 语句块结束 */
    else if (g_scaleJob >= JOB_DROP) /* 否则若 当前称重任务 不小于 投放称重 成立 */
    { /* 进入语句块 */
        float rawGrams = Hx_Grams(g_scaleSamples); /* 定义 rawGrams，把称重码换算成克 */
        float weight = (rawGrams - g_profile.tareCounts) / 1000.0f; /* 定义 weight，初值为 (rawGrams - 去皮码值) / 1000.0f */
        if (rawGrams != -3.1415926f) /* 若 rawGrams 不等于 -3.1415926f 成立 */
        { /* 进入语句块 */
            if (g_scaleJob == JOB_DROP) /* 若 当前称重任务 等于 投放称重 成立 */
            { /* 进入语句块 */
                float deltaKg = weight - g_openLoad; /* 定义 deltaKg，初值为 weight - 开门时重量 */
                if (deltaKg < g_profile.minGrams / 1000.0f) /* 若 deltaKg 小于 最小有效克数 / 1000.0f 成立 */
                    deltaKg = 0; /* deltaKg 设为 0 */
                deltaKg = roundf(deltaKg * 100.0f) / 100.0f; /* deltaKg 取 四舍五入到整数浮点 */
                weight = roundf(weight * 100.0f) / 100.0f; /* weight 取 四舍五入到整数浮点 */
                Pkt_Load(1204, deltaKg, weight); /* 应答称重结果 */
                g_lastReportedLoad = weight; /* 上次上报重量 设为 weight */
            } /* 语句块结束 */
            else if (g_scaleJob == JOB_QUERY && g_prevScaleJob != JOB_DROP) /* 否则若 当前称重任务 等于 查询重量 并且 上一次称重任务 不等于 投放称重 成立 */
                Pkt_Status(g_inputs.full, 0, 0, weight); /* 应答满箱、烟感和重量 */
            else if (g_scaleJob == JOB_TARE) /* 否则若 当前称重任务 等于 去皮 成立 */
            { /* 进入语句块 */
                g_hostCode = 1401; /* 数字命令号 设为 1401 */
                g_profile.tareCounts = rawGrams; /* 去皮码值 设为 rawGrams */
                Cfg_Commit(); /* 把当前参数保存到Flash */
                Pkt_Plain(&g_hostCode, KIND_NUMBER); /* 应答一条简单结果 */
            } /* 语句块结束 */
            else if (g_scaleJob == JOB_BASE) /* 否则若 当前称重任务 等于 记录开门重量 成立 */
                g_openLoad = weight; /* 开门时重量 设为 weight */

            g_prevScaleJob = g_scaleJob; /* 上一次称重任务 执行 当前称重任务 */
            g_scaleJob = JOB_IDLE; /* 当前称重任务 执行 称重空闲 */
        } /* 语句块结束 */
    } /* 语句块结束 */
} /* 语句块结束 */
