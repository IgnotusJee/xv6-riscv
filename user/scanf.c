#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#include <stdarg.h>

#define EOF (-1)

// 输入缓冲区结构
struct Input {
  int fd;   // 文件描述符
  int back; // 回退字符（-1表示没有）
};

// 从输入流获取字符
static int getch(struct Input *in) {
  // 如果存在回退字符，优先返回
  if (in->back != -1)
  {
    int c = in->back;
    in->back = -1;
    return c;
  }

  char c;
  // 从文件描述符读取字符
  if (read(in->fd, &c, 1) > 0)
    return (unsigned char)c;
  return EOF;
}

// 回退字符到输入流
static void ungetch(struct Input *in, int c) {
  in->back = c;
}

// 跳过空白字符
static void skip_space(struct Input *in) {
  int c;
  while ((c = getch(in)) == ' ')
    ;
  if (c != EOF)
    ungetch(in, c);
}

// 判断是否为数字字符
static int is_digit(int c) {
  return c >= '0' && c <= '9';
}

// 字符转数字
static int digit_to_val(int c, int base) {
  int value = 0;
  if (c >= '0' && c <= '9')
    value = c - '0';
  else if (c >= 'a' && c <= 'f')
    value = c - 'a' + 10;
  else if (c >= 'A' && c <= 'F')
    value = c - 'A' + 10;
  return (value < base) ? value : -1;
}

// 核心扫描函数
static int vscanf_internal(struct Input *in, const char *fmt, va_list ap) {
  int count = 0; // 成功赋值计数器

  for (int i = 0; fmt[i]; i++)
  {
    if (fmt[i] == ' ')
    {
      // 跳过格式字符串中的连续空白
      while (fmt[i + 1] == ' ')
        i++;
      // 跳过输入中的空白
      skip_space(in);
      continue;
    }

    if (fmt[i] != '%')
    {
      // 普通字符需要精确匹配
      int c = getch(in);
      if (c != fmt[i])
      {
        if (c != EOF)
          ungetch(in, c);
        return count;
      }
      continue;
    }

    // 解析格式标志
    i++; // 跳过'%'
    int long_flag = 0;

    // 处理长度修饰符
    if (fmt[i] == 'l')
    {
      long_flag = 1;
      i++;
      if (fmt[i] == 'l')
      {
        long_flag = 2;
        i++;
      }
    }

    char type = fmt[i];
    int *ip;
    uint *up;
    char *sp;

    switch (type)
    {
    case 'd':         // 十进制整数
      skip_space(in); // 跳过空白
      int negative = 0;
      int value = 0;
      int c = getch(in);

      // 处理符号
      if (c == '-')
      {
        negative = 1;
        c = getch(in);
      }
      else if (c == '+')
      {
        c = getch(in);
      }

      // 验证数字
      if (!is_digit(c))
      {
        ungetch(in, c);
        return count;
      }

      // 转换数字
      do
      {
        value = value * 10 + (c - '0');
      } while (is_digit(c = getch(in)));

      if (c != EOF)
        ungetch(in, c);

      if (negative)
        value = -value;

      // 根据长度标志存储结果
      if (long_flag == 0)
      {
        ip = va_arg(ap, int *);
        *ip = value;
      }
      else if (long_flag == 1)
      {
        long *lp = va_arg(ap, long *);
        *lp = value;
      }
      else
      {
        long long *llp = va_arg(ap, long long *);
        *llp = value;
      }
      count++;
      break;

    case 'u': // 无符号十进制
      skip_space(in);
      value = 0;
      c = getch(in);

      if (!is_digit(c))
      {
        ungetch(in, c);
        return count;
      }

      do
      {
        value = value * 10 + (c - '0');
      } while (is_digit(c = getch(in)));

      if (c != EOF)
        ungetch(in, c);

      if (long_flag == 0)
      {
        up = va_arg(ap, uint *);
        *up = value;
      }
      else if (long_flag == 1)
      {
        unsigned long *ulp = va_arg(ap, unsigned long *);
        *ulp = value;
      }
      else
      {
        unsigned long long *ullp = va_arg(ap, unsigned long long *);
        *ullp = value;
      }
      count++;
      break;

    case 'x': // 十六进制整数
      skip_space(in);
      value = 0;
      int digit;
      c = getch(in);

      // 转换十六进制数字
      while ((digit = digit_to_val(c, 16)) >= 0)
      {
        value = value * 16 + digit;
        c = getch(in);
      }

      if (c != EOF)
        ungetch(in, c);

      // 根据长度标志存储结果
      if (long_flag == 0)
      {
        up = va_arg(ap, uint *);
        *up = value;
      }
      else if (long_flag == 1)
      {
        unsigned long *ulp = va_arg(ap, unsigned long *);
        *ulp = value;
      }
      else
      {
        unsigned long long *ullp = va_arg(ap, unsigned long long *);
        *ullp = value;
      }
      count++;
      break;

    case 'p': // 指针地址
      skip_space(in);
      value = 0;
      c = getch(in);

      // 转换十六进制数字
      while ((digit = digit_to_val(c, 16)) >= 0)
      {
        value = value * 16 + digit;
        c = getch(in);
      }

      if (c != EOF)
        ungetch(in, c);

      // 指针大小总是系统字长
      void **pp = va_arg(ap, void **);
      *pp = (void *)(uintptr_t)value;
      count++;
      break;

    case 's': // 字符串
      skip_space(in);
      sp = va_arg(ap, char *);
      c = getch(in);

      // 读取非空白字符
      while (c != EOF && c != ' ')
      {
        *sp++ = c;
        c = getch(in);
      }
      *sp = '\0'; // 字符串终止符

      if (c != EOF)
        ungetch(in, c);
      count++;
      break;

    case 'c': // 单个字符
      // 不跳过空白
      sp = va_arg(ap, char *);
      c = getch(in);

      if (c == EOF)
        return count;

      *sp = c;
      count++;
      break;

    default:
      // 处理无效格式
      return count;
    }
  }

  return count;
}

// 变参版本
int _vscanf(int fd, const char *fmt, va_list ap) {
  struct Input in = {
      .fd = fd,
      .back = -1};
  return vscanf_internal(&in, fmt, ap);
}

// 格式化输入（文件描述符）
int _fscanf(int fd, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int count = _vscanf(fd, fmt, ap);
  va_end(ap);
  return count;
}

// 格式化输入（标准输入）
int scanf(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int count = _vscanf(0, fmt, ap);
  va_end(ap);
  return count;
}
