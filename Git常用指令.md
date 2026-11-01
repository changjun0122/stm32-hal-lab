# Git 常用指令（忘的时候翻这个）

## 每天只用这一条

在项目文件夹里右键 → Open Git Bash here，然后敲：

```bash
git add . && git commit -m "今天做了什么" && git push
```

三件事连起来做：看看改了啥 → 存档 → 传到网上。

---

## 日常操作

| 我想干什么 | 敲什么 | 它在做什么 |
|---|---|---|
| 存档并上传 | `git add . && git commit -m "说明" && git push` | 最常用，三合一 |
| 只存档，先不上传 | `git add . && git commit -m "说明"` | 存在本地 |
| 把没上传的补传上去 | `git push` | 只上传 |
| 看看我改了什么 | `git status` | 列出还没存档的改动 |
| 看看存过哪些档 | `git log --oneline` | 一行一条历史 |
| 看某个文件具体改了哪几行 | `git diff 文件名` | 逐行对比 |

---

## 后悔药

| 我想干什么 | 敲什么 | 后果 |
|---|---|---|
| 丢掉所有没存档的改动 | `git checkout -- .` | 回到上次存档的样子，这次改的东西没了 |
| 撤回上一次存档，改动保留 | `git reset --soft HEAD~1` | 存档记录取消，代码还在 |
| 撤回上一次存档，改动也丢 | `git reset --hard HEAD~1` | **危险**，真的会删掉，慎用 |

---

## 新项目从零开始

按顺序做：

```bash
git init                                              # 1. 让 Git 开始管这个文件夹
git add . && git commit -m "初始化"                    # 2. 存第一份
git remote add origin git@github.com:changjun0122/仓库名.git   # 3. 连到网上
git push -u origin main                               # 4. 第一次上传
```

做完之后，这个项目就只用开头那一行日常指令了。

**换电脑后把仓库下载下来：**

```bash
git clone git@github.com:changjun0122/仓库名.git
```

---

## 报错对照

| 报错 | 什么意思 | 怎么办 |
|---|---|---|
| `command not found` | 命令拼错了 | 检查空格，`git push` 不是 `gitpush` |
| `nothing to commit` | 没有新改动 | 正常，你还没改东西 |
| `Permission denied (publickey)` | 密钥没配好 | 检查 GitHub 上的 SSH key 还在不在 |
| `failed to push some refs` | 网上有你本地没有的内容 | 先 `git pull --rebase` 再 push |
| `Please tell me who you are` | 没配名字和邮箱 | 重新跑 `git config --global user.name` 和 `user.email` |

---

## 记住三个词就够了

- **add** = 把改动挑进这一次存档
- **commit** = 存档，附一句说明
- **push** = 上传到网上

---

## 我的仓库

- 练习用：<https://github.com/changjun0122/git-start>
- 实验合集：<https://github.com/changjun0122/stm32-hal-lab>
