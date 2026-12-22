/**
 * Copyright (c) 2020 ~ 2021 KylinSec Co., Ltd.
 * kiran-session-guard is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 * See the Mulan PSL v2 for more details.
 *
 * Author:     liuxinhao <liuxinhao@kylinos.com.cn>
 */


#ifndef PAM_AUTH_PUBLIC_PAM_MESSAGE_H_
#define PAM_AUTH_PUBLIC_PAM_MESSAGE_H_

#include <QJsonDocument>
#include <QString>
#include <QtCore>

class PamEvent
{
    Q_GADGET
public:
    enum Type
    {
        Error,
        PromptRequest,
        PromptReply,
        Message,
        Complete,
        LAST
    };
    Q_ENUM(Type);

    PamEvent(Type type, QString textInfo):m_type(type),m_text(textInfo){};
    virtual ~PamEvent(){};

    inline Type type() { return m_type; };
    inline QString text() { return m_text; };

private:
    Type m_type;
    QString m_text;
};

class ErrorEvent : public PamEvent
{
public:
    ErrorEvent(QString textInfo) : PamEvent(Error, textInfo){};
    ~ErrorEvent()=default;
};

class PromptRequestEvent : public PamEvent
{
public:
    PromptRequestEvent(bool isSecret, QString textInfo)
        : PamEvent(PromptRequest, textInfo),
          m_isSecret(isSecret){};
    ~PromptRequestEvent() = default;

    inline bool secret() { return m_isSecret; };

private:
    bool m_isSecret;
};

class PromptReplyEvent : public PamEvent
{
public:
    PromptReplyEvent(bool result, QString textInfo)
        : PamEvent(PromptReply, textInfo)
          ,m_result(result){};
    ~PromptReplyEvent() = default;

    inline bool result() { return m_result; };

private:
    bool m_result;
};

class MessageEvent : public PamEvent
{
public:
    MessageEvent(bool isError, QString textInfo)
        : PamEvent(Message, textInfo)
          ,m_isError(isError){};
    ~MessageEvent() = default;

    inline bool isError() { return m_isError; };

private:
    bool m_isError;
};

class CompleteEvent : public PamEvent
{
public:
    CompleteEvent(bool isComplete, bool authRes, QString textInfo)
        : PamEvent(Complete, textInfo),
          m_isComplete(isComplete),
          m_authResult(authRes){};
    ~CompleteEvent() = default;

    inline bool isComplete() { return m_isComplete; };
    inline bool authResult() { return m_authResult; };

private:
    bool m_isComplete;
    bool m_authResult;
};

enum PamRecvResult
{
    PAM_RECV_OK,
    PAM_RECV_EOF,  // 在两帧之间收到 EOF
    PAM_RECV_ERROR
};

bool kiran_pam_message_send_event(int fd, PamEvent* event);
PamRecvResult kiran_pam_message_recv_event(int fd, PamEvent** event);
void kiran_pam_message_free(PamEvent** event);

#endif  //PAM_AUTH_PUBLIC_PAM_MESSAGE_H_