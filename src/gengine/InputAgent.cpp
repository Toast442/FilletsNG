/*
 * Copyright (C) 2004 Ivo Danihelka (ivo@danihelka.net)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */
#include "InputAgent.h"

#include "KeyBinder.h"
#include "InputHandler.h"

#include "MessagerAgent.h"
#include "SimpleMsg.h"
#include "UnknownMsgException.h"
#include "Name.h"
#include "MouseStroke.h"

#include "SDL2/SDL.h"

//-----------------------------------------------------------------
/**
 * Enable text input.
 * Set console handler to ScriptAgent.
 *
 * NOTE: InputAgent init must be after VideoAgent.
 * NOTE: KeyConsole() use Path which asks OptionAgent
 */
    void
InputAgent::own_init()
{
    m_keyBinder = new KeyBinder();
    m_handler = NULL;
    m_ignoreText = false;
    m_keys = SDL_GetKeyboardState(NULL);
    SDL_StartTextInput();
}
//-----------------------------------------------------------------
    void
InputAgent::own_update()
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                {
                    BaseMsg *msg = new SimpleMsg(Name::APP_NAME, "quit");
                    MessagerAgent::agent()->forwardNewMsg(msg);
                    break;
                }
            case SDL_KEYDOWN:
                keyDown(event.key.keysym);
                break;
            case SDL_TEXTINPUT:
                if (m_handler && !m_ignoreText) {
                    m_handler->textInput(event.text.text);
                }
                break;
            case SDL_KEYUP:
                if (m_handler) {
                    m_handler->keyUp(KeyStroke(event.key.keysym));
                }
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (m_handler) {
                    m_handler->mouseEvent(MouseStroke(event.button));
                }
                break;
            default:
                break;
        }
    }

    if (m_handler) {
        Uint8 buttons;
        V2 mouseLoc = getMouseState(&buttons);
        m_handler->mouseState(mouseLoc, buttons);
    }
}
//-----------------------------------------------------------------
/**
 * Forward pressed key.
 * Text from a key which has changed the handler is ignored,
 * i.e. the key which opens console is not typed into it.
 */
    void
InputAgent::keyDown(const SDL_Keysym &keysym)
{
    InputHandler *oldHandler = m_handler;
    m_keyBinder->keyDown(keysym);
    if (m_handler) {
        m_handler->keyEvent(KeyStroke(keysym));
    }
    m_ignoreText = (m_handler != oldHandler);
}
//-----------------------------------------------------------------
/**
 * Delete console.
 */
    void
InputAgent::own_shutdown()
{
    delete m_keyBinder;
}
//-----------------------------------------------------------------
void
InputAgent::installHandler(InputHandler *handler)
{
    if (m_handler) {
        m_handler->takePressed(NULL);
        m_handler->mouseState(V2(-1, -1), 0);
    }
    m_handler = handler;
    if (m_handler) {
        m_handler->takePressed(m_keys);
        Uint8 buttons;
        V2 mouseLoc = getMouseState(&buttons);
        m_handler->mouseState(mouseLoc, buttons);
    }
}
//-----------------------------------------------------------------
/**
 * Return mouse location.
 * @param out_buttons place where to store state of buttons
 * @return (mouseX, mouseY)
 */
    V2
InputAgent::getMouseState(Uint8 *out_buttons)
{
    int x;
    int y;
    Uint8 pressed = static_cast<Uint8>(SDL_GetMouseState(&x, &y));
    if (out_buttons) {
        *out_buttons = pressed;
    }
    return V2(x, y);
}


