# myRedis

自己动手写一个 Redis 的学习过程记录。

以《Build Your Own Redis with C/C++》（见 `references/`）为主线，从零实现一个 Redis：socket 编程 → TCP server/client → 事件循环 → key-value 服务器，再到哈希表、AVL 树、有序集合、TTL、线程池等进阶主题。

## 目录

- `references/` — 教材（只读）
- `notes/学习笔记.md` — 学习笔记与问答记录（复习主入口）
- `assets/` — 截图 / 手绘图归档
- 其余为过程中写下的 Redis 源码

## 说明

- 这是一份**个人学习实践**，目标是借动手写 Redis 补强计算机网络、数据结构与 Linux 系统编程，而非生产级实现。
- 交互规则见 `AGENTS.md`。
