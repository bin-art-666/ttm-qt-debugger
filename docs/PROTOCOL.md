# TTM 串口协议 v1

115200、8 数据位、无校验、1 停止位，无流控。UTF-8 / ASCII 文本，以 LF 结束，接受 CRLF。每条最多4096字节，超长整条丢弃并在下一换行恢复。普通终端输出不作为指令执行。

命令：`@CMD <id> <words>\n`。id 由1～32位字母、数字、下划线或短横线组成。

| words | 含义 |
|---|---|
| PING | 返回 OK PONG |
| STATUS GET | 返回 LED / BEEP 节点真实读数，缺失为 NA |
| LED SET 0 / 1 | 关闭 / 打开 LED，写入后读回 |
| BEEP SET 0 / 1 | 关闭 / 打开蜂鸣器 |
| BEEP PULSE 20…3000 | 鸣叫指定毫秒，自动关闭 |
| SESSION CLOSE | 回复后退出，恢复控制台 |

回复：`@RSP <id> OK ...` 或 `@RSP <id> ERR ...`。
事件：`@EVT KEY <Linux键码> DOWN/UP`、`@EVT BEEP 0`、`@EVT TOUCH ...`。
本地触摸事件在操作成功时上报，详细结果可以通过 STATUS GET 查询。

PC 控制按钮等待回复2.5秒，超时显示“执行状态未知”，不自动重试。通用发送区可发送任意字节，不要求遵守设备协议。HEX 模式追加 LF 会额外发送0A，可手动取消。

仅在 --board 模式解析并执行命令，无 shell 执行功能。协议用于直接连接实验设备，没有网络认证能力。

## ARM GUI 扩展事件

- @EVT READY TTM_GUI_V2：图形界面串口已接管。
- @EVT STATE LED <值或NA> BEEP <值或NA>：两种硬件的节点状态。
- @EVT TOUCH LED SET 1 / LED SET 0 / BEEP PULSE 200 / BEEP SET 0：ARM 本地按钮成功执行后的操作事件，随后上报 STATE。

PC 打开串口自动发送 PING，成功后发送 STATUS GET。收到 TOUCH/STATE、按键和蜂鸣器自动关闭事件时更新状态区，HEX 接收模式下同样有效。按键次数按 DOWN 边沿统计，重复 DOWN 不重复计数。
