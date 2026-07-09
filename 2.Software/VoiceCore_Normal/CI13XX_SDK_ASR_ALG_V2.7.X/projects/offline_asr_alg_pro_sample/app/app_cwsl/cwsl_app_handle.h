#ifndef __CWSL_APP_HANDLE_H__
#define __CWSL_APP_HANDLE_H__

#include "system_msg_deal.h"
#include "cwsl_manage.h"


typedef enum
{
    ///tag-insert-cwsl-remind-play-id-functioncode-pos-8
    //cwsl_remind_play_id_function
    CWSL_DELETE_ALL                  = 192,      // 全部删除
    CWSL_DELETE_CMD                  = 193,      // 删除命令词
    CWSL_DELETE_WAKE                 = 194,      // 删除唤醒词
    CWSL_REGISTRATION_NEXT           = 195,      // 学习下一个
    CWSL_REGISTRATION_CMD            = 196,      // 学习命令词
    CWSL_REGISTRATION_WAKE           = 197,      // 学习唤醒词
    CWSL_DELETE_FUNC                 = 198,      // 我要删除
    CWSL_EXIT_DELETE                 = 199,      // 退出删除
    CWSL_EXIT_REGISTRATION           = 200,      // 退出学习
    CWSL_REGISTER_AGAIN              = 201,      // 重新学习
    CWSL_SPEAK_AGAIN                 = 202,      // 再说一次
    CWSL_REG_FAILED                  = 203,      // 学习失败
    CWSL_DATA_ENTERY_FAILED           = 204,      // 学习失败版本二
    CWSL_REGISTRATION_ALL           = 205,      // 学习完成
    CWSL_REGISTRATION_SUCCESSFUL     = 206,      // 学习成功
    CWSL_REG_FAILED_DEFAULT_CMD_CONFLICT           = 207,      // 指令冲突
    CWSL_TOO_SHORT                   = 208,      // 语音长度不够
    CWSL_TEMPLATE_FULL               = 209,      // 超过上限
    CWSL_DELETE_SUCCESSFUL           = 210,      // 删除成功


    CWSL_DEFAULT = 1000000
}cicwsl_func_index;


////cwsl process ASR message///////////////////////////////////////////////
/**
 * @brief 命令词自学习消息处理函数
 * 
 * @param asr_msg ASR识别结果消息
 * @param cmd_handle 命令词handle
 * @param cmd_id 命令词ID
 * @retval 1 数据有效,消息已处理
 * @retval 0 数据无效,消息未处理
 */
uint32_t cwsl_app_process_asr_msg(sys_msg_asr_data_t *asr_msg, cmd_handle_t *cmd_handle, uint16_t cmd_id);

// cwsl_manage模块复位，用于系统退出唤醒状态时调用
int cwsl_app_reset();

#endif  // __CWSL_APP_HANDLE_H__
