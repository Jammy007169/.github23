/**
 * @file    command.h
 * @brief   串口命令解析模块
 * @author  成员3
 */
#ifndef __COMMAND_H
#define __COMMAND_H

void Cmd_PrintHelp(void);
void Cmd_Execute(const char *line);

#endif
