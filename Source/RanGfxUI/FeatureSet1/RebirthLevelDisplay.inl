void CBasicLevelDisplay::TranslateUIMessage(UIGUID control,DWORD message) {
    if(control==PAID_REBIRTH_BUTTON && CHECK_MOUSEIN_LBUPLIKE(message)) {
        GLCharacter* player=m_pGaeaClient->GetCharacter();
        if(player) player->RequestGSPaidRebirth(false);
        return;
    }
    if(control!=REBIRTH_VISUAL_MODE || !CHECK_MOUSEIN_LBUPLIKE(message))return;
    gsfeature::CycleRebirthVisualMode();
    const std::string text=gsfeature::RebirthEffectModeText();
    m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::LIGHTSKYBLUE,text.c_str());
}
