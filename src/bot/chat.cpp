// CChatClass -- conversa dos bots. RECUPERADO de decomp_raw/CChatClass (+ funcoes livres dos tipos aninhados).
// [OK] = conferido no assembly; [?] = adivinhado.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "gamerules.h"
#include "esf_classes.h"
#include "bot.h"
#include "CBotManager.h"
#include "CChatClass.h"
#include <iostream>
#include <ctype.h>
#include "esf_util.h"

extern CBotManager BotManager;
extern CBaseEntity *UTIL_PlayerByIndex(int iIndex);

// ---------------------------------------------------------------- tipos aninhados
CChatClass::CChatSentence::CChatSentence(const char *szText, bool bModify, unsigned char ucPct, unsigned char ucR, unsigned char ucN)
{
    pszText = new char[strlen(szText) + 1];
    bCanModify = bModify;
    ucPercent = ucPct;
    ucNumRandom = ucR;
    ucNumName = ucN;
    strcpy(pszText, szText);
    szName[0] = 0;
}

CChatClass::CChatSentence::~CChatSentence()
{
    if (pszText)
    {
        delete[] pszText;
        pszText = 0;
    }
}

CChatClass::CChatNode::CChatNode(const char *szKey, EKeyType eType)
{
    pSentences = new TList<CChatSentence *>;
    pszKey = 0;
    iType = eType;
    iTotalPercent = 0;
    iNumSentences = 0;
    if (eType == KEY_TOKEN)
    {
        pszKey = new char[2];
        pszKey[0] = szKey[0];
        pszKey[1] = 0;
        return;
    }
    pszKey = new char[strlen(szKey) + 1];
    strcpy(pszKey, szKey);
}

CChatClass::CChatNode::~CChatNode()
{
    if (pszKey && *pszKey)                       // [OK] o binario testa o primeiro caractere
    {
        delete[] pszKey;
        pszKey = 0;
    }
    if (pSentences)
    {
        while (pSentences->head)
        {
            CChatSentence *pS = pSentences->PopFront();
            delete pS;
        }
        pSentences->ClearLinks();
        delete pSentences;
        pSentences = 0;
    }
}

int CChatClass::CChatNode::GetRegularVal(void)
{
    if (iTotalPercent && iNumSentences)
        return iTotalPercent / iNumSentences;
    return 0;
}

// Adiciona uma frase ao no. Prefixos aceitos: '!' (nao modificar), "UV:<n>" (peso 0..100, padrao 50).
// Conta "%r" (jogador aleatorio) e "%n" (nome) na frase.
CChatClass::CChatNode *CChatClass::CChatNode::AddSentence(const char *szSentence)
{
    short iter = 0;
    unsigned char ucR = 0, ucN = 0;
    int iWeight = 50;
    bool bModify = true;
    short sLen = (short)strlen(szSentence);

    if (iter < sLen && *szSentence)
    {
        do
        {
            char c = szSentence[iter];
            if (c != ' ' && c != '\t')
            {
                if (c == '!')
                    bModify = false;
                else
                {
                    if (strncasecmp(&szSentence[iter], "UV:", 3))
                        break;
                    iter += 3;
                    short j = iter;
                    if (j < sLen && j <= 0x4f)
                    {
                        if (szSentence[j] && (szSentence[j] == ' ' || szSentence[j] == '\t'))
                        {
                            while (1)
                            {
                                j++;
                                if (j >= sLen || j > 0x4f || !szSentence[j])
                                    break;
                                if (szSentence[j] == ' ')
                                    continue;
                                if (szSentence[j] != '\t')
                                    break;
                            }
                        }
                    }
                    if (szSentence + j && szSentence[j])
                    {
                        char szBuf[80];
                        memset(szBuf, 0, sizeof(szBuf));
                        strcpy(szBuf, szSentence);
                        char *pTok = strtok(szBuf + j, " ");
                        if (pTok && *pTok)
                        {
                            iWeight = strtol(pTok, 0, 10);
                            iter = (short)(j + strlen(pTok));
                            continue;                    // [OK] vai direto para a condicao do laco
                        }
                    }
                }
            }
            iter++;
        } while (iter < sLen && iter <= 79 && szSentence[iter]);
    }

    sLen = (short)strlen(szSentence);
    for (char i = 0; (short)(sLen - 1) > 0 && i < (unsigned short)sLen - 1; i++)
    {
        if (szSentence[(int)i] == '%')
        {
            if (szSentence[i + 1] == 'r')
                ucR++;
            else if (szSentence[i + 1] == 'n')
                ucN++;
        }
    }
    if (iWeight > 100)
        iWeight = 100;
    else if (iWeight < 0)
        iWeight = 0;

    CChatSentence *pS = new CChatSentence(&szSentence[iter], bModify, (unsigned char)iWeight, ucR, ucN);
    pSentences->Append(pS);
    iNumSentences++;
    iTotalPercent += iWeight;
    return this;
}

CChatClass ChatClass;   // [OK] objeto global (0x394 bytes em .bss)

// ---------------------------------------------------------------- construtor / destrutor
CChatClass::CChatClass()
{
    m_pWelcomeNode = new CChatNode("", KEY_DEFAULT);          // [OK] tipo 3, lista vazia
    m_pNormalNodes = new TList<CChatNode *>;
    m_pTauntNodes = new TList<CChatNode *>;
    m_pWhineNodes = new TList<CChatNode *>;
    memset(m_PrevMsg, 0, sizeof(m_PrevMsg));
    for (unsigned char i = 0; i <= 4; i++)                       // [OK] zera as 3 listas de frases recentes (+0x358/+0x36c/+0x380)
    {
        m_pRecentNormal[i] = 0;
        m_pRecentWhine[i] = 0;
        m_pRecentTaunt[i] = 0;
    }
}

static void DeleteNodeList(TList<CChatClass::CChatNode *> *&pList)
{
    if (!pList)
        return;
    while (pList->head)
    {
        CChatClass::CChatNode *pNode = pList->PopFront();
        if (pNode)
            delete pNode;
    }
    pList->ClearLinks();
    delete pList;
    pList = 0;
}

CChatClass::~CChatClass()
{
    if (m_pWelcomeNode)
    {
        delete m_pWelcomeNode;
        m_pWelcomeNode = 0;
    }
    DeleteNodeList(m_pNormalNodes);
    DeleteNodeList(m_pTauntNodes);
    DeleteNodeList(m_pWhineNodes);
}

// ---------------------------------------------------------------- busca de nos
char CChatClass::KeyWordIsInNodeList(CChatNode *pNode, const char *szKey)
{
    if (pNode->iType != KEY_TOKEN && szKey && *szKey)
        return !strcasecmp(szKey, pNode->pszKey);
    return 0;
}

char CChatClass::KeyTokenIsInNodeList(CChatNode *pNode, char cKey)
{
    if (pNode->iType == KEY_TOKEN)
        return cKey == *pNode->pszKey;
    return 0;
}

static void AddSentenceToList(CChatClass *pThis, TList<CChatClass::CChatNode *> *pList, const char *szSentence, const char *szKey,
                              CChatClass::EKeyType eType, bool bToken)
{
    CChatClass::CChatNode *pFound = 0;
    TLink<CChatClass::CChatNode *> *pLink = pList->head;
    while (pLink)
    {
        TLink<CChatClass::CChatNode *> *pNext = pLink->next;
        if (bToken ? pThis->KeyTokenIsInNodeList(pLink->data, *szKey) : pThis->KeyWordIsInNodeList(pLink->data, szKey))
        {
            pFound = pLink->data;
            break;
        }
        pLink = pNext;
    }
    if (pFound)
    {
        pFound->AddSentence(szSentence);
        return;
    }
    CChatClass::CChatNode *pNode = new CChatClass::CChatNode(szKey, eType);
    pNode->AddSentence(szSentence);
    pList->Append(pNode);
}

void CChatClass::AddNormalChatSentence(const char *szSentence, const char *szKey, EKeyType eType)
{
    AddSentenceToList(this, m_pNormalNodes, szSentence, szKey, eType, eType == KEY_TOKEN);   // [OK] so a lista normal aceita token
}

void CChatClass::AddTauntChatSentence(const char *szSentence, const char *szKey, EKeyType eType)
{
    AddSentenceToList(this, m_pTauntNodes, szSentence, szKey, eType, false);
}

void CChatClass::AddWhineChatSentence(const char *szSentence, const char *szKey, EKeyType eType)
{
    AddSentenceToList(this, m_pWhineNodes, szSentence, szKey, eType, false);
}

// ---------------------------------------------------------------- depuracao
void CChatClass::LogChatLists(void) {}                       // [OK] corpo vazio no binario
void CChatClass::LogChatNode(CChatNode *pNode) {}            // [OK]
void CChatClass::LogChatSentences(CChatSentence *pSentence) {}   // [OK]
void CChatClass::LogPrevMessages(void)                       // [OK] so o laco 0..4, sem efeito
{
    for (int i = 0; i <= 4; i++)
        ;
}

void CChatClass::PrintChatSentence(CChatSentence *pSentence)
{
    char szNum[25];
    std::cout << "Sentence: ";
    std::cout << pSentence->pszText;
    std::cout << " CanModify: ";
    sprintf(szNum, "%d", pSentence->bCanModify);
    std::cout << szNum;
    std::cout << " UV: ";
    sprintf(szNum, "%d", pSentence->ucPercent);
    std::cout << szNum;
    std::cout << "\n";
}

void CChatClass::PrintChatNode(CChatNode *pNode)
{
    if (pNode->iType == KEY_WORD)
    {
        std::cout << "Node using keyword: ";
        std::cout << pNode->pszKey;
        std::cout << "\n";
    }
    else if (pNode->iType == KEY_WORD2)
    {
        std::cout << "Node using keyword2: ";
        std::cout << pNode->pszKey;
        std::cout << "\n";
    }
    else
    {
        char szNum[25];
        std::cout << "Node using key token: ";
        memset(szNum, 0, sizeof(szNum));
        sprintf(szNum, "%d", *pNode->pszKey);
        std::cout << szNum;
        std::cout << "\n";
    }
    std::cout << "Sentences of this node: \n\n";
    for (TLink<CChatSentence *> *l = pNode->pSentences->head; l; l = l->next)
        PrintChatSentence(l->data);
    std::cout << "\nEnd node\n";
}

void CChatClass::PrintChatSentences(void)
{
    std::cout << "Welecome sentences:\n\n";                   // [OK] erro de digitacao do original
    for (TLink<CChatSentence *> *l = m_pWelcomeNode->pSentences->head; l; l = l->next)
        PrintChatSentence(l->data);
    std::cout << "\n\nNormal sentences\n\n";
    for (TLink<CChatNode *> *l = m_pNormalNodes->head; l; l = l->next)
        PrintChatNode(l->data);
    std::cout << "\n\nTaunt sentences\n\n";
    for (TLink<CChatNode *> *l = m_pTauntNodes->head; l; l = l->next)
        PrintChatNode(l->data);
    std::cout << "\n\nWhine sentences\n\n";
    for (TLink<CChatNode *> *l = m_pWhineNodes->head; l; l = l->next)
        PrintChatNode(l->data);
}

// ---------------------------------------------------------------- texto
void CChatClass::CutSpaces(const char *szIn, char *szOut)
{
    int i = 0;
    if (*szIn == ' ')
    {
        do
            i++;
        while (i <= 79 && szIn[i] == ' ');
    }
    char *p = szOut;
    for (; i <= 79 && szIn[i]; i++)
        *p++ = szIn[i];
    *p = 0;
    for (int j = (int)strlen(szOut) - 1; j > 0; j--)
    {
        if (szOut[j] != ' ')
            return;
        szOut[j] = 0;
    }
}

static const char *g_szTag1[22] = { "-=", "-[", "-]", "-}", "-{", "<[", "<]", "[-", "]-", "{-", "}-", "[[", "[", "{", "]", "}", "<", ">", "-", "|", "=", "+" };
static const char *g_szTag2[22] = { "=-", "]-", "[-", "{-", "}-", "]>", "[>", "-]", "-[", "-}", "-{", "]]", "]", "}", "[", "{", ">", "<", "-", "|", "=", "+" };

// Remove as "tags" decorativas de nomes ([xx]nome, -=nome=-, ...). Devolve 1 se algo foi cortado.
int CChatClass::CutTags(const char *szIn, char *szOut)
{
    char szBuf[32];
    int iCut = 0;

    strncpy(szBuf, szIn, 31);
    szBuf[31] = 0;
    for (int i = 0; i <= 21; i++)
    {
        char *p = strstr(szBuf, g_szTag1[i]);
        char *q = p ? strstr(p + strlen(g_szTag1[i]), g_szTag2[i]) : NULL;
        if (p && q && p < q)
        {
            char *src = q + strlen(g_szTag2[i]);            // remove da tag de abertura ate o fim da tag de fechamento
            char *dst = p;
            while (*src)
                *dst++ = *src++;
            *dst = *src;
            iCut = 1;
        }
    }
    strcpy(szOut, szBuf);
    CutSpaces(szOut, szBuf);
    if (strlen(szBuf) == 0)
    {
        // nada sobrou: refaz tirando so os simbolos das tags
        strncpy(szBuf, szIn, 31);
        szBuf[31] = 0;
        for (int i = 0; i <= 21; i++)
        {
            char *p = strstr(szBuf, g_szTag1[i]);
            char *q = p ? strstr(p + strlen(g_szTag1[i]), g_szTag2[i]) : NULL;
            if (p && q && p < q)
            {
                char *src = p + strlen(g_szTag1[i]);
                char *dst = p;
                while (*src)
                    *dst++ = *src++;
                *dst = *src;
                q[-(int)strlen(g_szTag2[i])] = 0;           // [OK] asm 14885c..14885e: q-(len+1)+1 == q[-len] indice relativo ao ponteiro antigo (como no binario)
            }
        }
    }
    CutSpaces(szBuf, szOut);
    szOut[31] = 0;
    return iCut;
}

void CChatClass::DropChars(const char *szIn, char *szOut)
{
    int iTries = 0;
    strcpy(szOut, szIn);
    int iLen = (int)strlen(szOut);
    int r = RANDOM_LONG(1, iLen - 1);
    bool bBad = !isalpha(szOut[r]) || szOut[r - 1] == '%';
    if (bBad)
    {
        if (iTries > 19)
            return;
        do
        {
            r = RANDOM_LONG(1, iLen - 1);
            bBad = !isalpha(szOut[r]) || szOut[r - 1] == '%';
        } while (iTries++, bBad && iTries <= 19);
    }
    if (iTries > 19)
        return;
    char *src = &szOut[r + 1];
    char *dst = &szOut[r];
    while (*src)
        *dst++ = *src++;
    *dst = *src;
}

void CChatClass::SwapChars(const char *szIn, char *szOut)
{
    int iTries = 0;
    strcpy(szOut, szIn);
    int iLen1 = (int)strlen(szOut) + 1;
    int r = RANDOM_LONG(1, iLen1 - 3);
    bool bBad = !isalpha(szOut[r]) || !isalpha(szOut[r + 1]) || szOut[r - 1] == '%';
    if (bBad)
    {
        if (iTries > 19)
            return;
        do
        {
            r = RANDOM_LONG(1, iLen1 - 3);
            bBad = !isalpha(szOut[r]) || !isalpha(szOut[r + 1]) || szOut[r - 1] == '%';
        } while (iTries++, bBad && iTries <= 19);
    }
    if (iTries > 19)
        return;
    char c = szOut[r];
    szOut[r] = szOut[r + 1];
    szOut[r + 1] = c;
}

// percentuais da personalidade (short): [15] cortar tags, [16] omitir letras, [17] trocar letras, [18] minusculas
#define PERS(p, i) (((short *)(p))[i])

void CChatClass::HumanizeName(bot_personality_s *pPers, const char *szIn, char *szOut)
{
    char szBuf[32];
    memset(szBuf, 0, sizeof(szBuf));
    if (RANDOM_LONG(1, 100) <= PERS(pPers, 15))
    {
        strncpy(szBuf, szIn, 31);
        while (CutTags(szBuf, szOut))
            strcpy(szBuf, szOut);
    }
    else
    {
        strncpy(szOut, szIn, 31);
        szOut[31] = 0;
    }
    if (RANDOM_LONG(1, 100) > PERS(pPers, 18))
        return;
    int i = 0;
    if (!szOut[0])
        return;
    while (1)
    {
        szOut[i] = tolower(szOut[i]);
        i++;
        if (i > 79 || !szOut[i])
            return;
    }
}

void CChatClass::MakeChatSentence(bot_personality_s *pPers, const char *szIn, char *szOut)
{
    char szBuf[80];
    memset(szBuf, 0, sizeof(szBuf));
    strncpy(szBuf, szIn, 79);
    if (RANDOM_LONG(1, 100) <= PERS(pPers, 16))
    {
        for (int i = RANDOM_LONG(1, 3); i; i--)
        {
            DropChars(szBuf, szOut);
            strcpy(szBuf, szOut);
        }
    }
    if (RANDOM_LONG(1, 100) <= PERS(pPers, 17))
    {
        for (int j = RANDOM_LONG(1, 2); j; j--)
        {
            SwapChars(szBuf, szOut);
            strcpy(szBuf, szOut);
        }
    }
    if (RANDOM_LONG(1, 100) <= PERS(pPers, 18))
    {
        for (int k = 0; szBuf[k]; k++)
            szBuf[k] = tolower(szBuf[k]);
    }
    strcpy(szOut, szBuf);
}

// Substitui "%n" por szName e "%r" pelo nome (humanizado) de outro jogador, evitando szName e szAvoid.
char *CChatClass::FillInNames(CBot *pBot, const char *szIn, char *szOut, char *szName, char *szAvoid)
{
    int iSrc = 0, iDst = 0;
    char szNames[32][33];
    char szHuman[32];
    szOut[0] = 0;

    char *pN = strstr((char *)szIn, "%n");
    while (1)
    {
        char *pR = strstr((char *)szIn + iSrc, "%r");
        if (!pN && !pR)
            break;
        int iNPos = pN ? (int)(pN - szIn) : 0;
        if (!pR || (pN && iNPos < (int)(pR - szIn)))
        {
            for (; szIn + iSrc < pN; iDst++)
                szOut[iDst] = szIn[iSrc++];
            szOut[iDst] = 0;
            iSrc += 2;
            strcat(szOut, szName);
            iDst += (int)strlen(szName);
        }
        else
        {
            int iCount = 0;
            for (int i = 1; i <= gpGlobals->maxClients; i++)
            {
                CBaseEntity *pPl = UTIL_PlayerByIndex(i);
                if ((CBaseEntity *)pPl == (CBaseEntity *)pBot)
                    continue;
                if (!BOTF(pBot, char, 0xa20))
                {
                    if (!UTIL_IsValidPlayer(pPl, 0, 0))
                        continue;
                }
                else if (!(BOTF(pBot, unsigned int, 0xaa8) & (1 << ((i - 1) & 31))))
                    continue;
                strcpy(szNames[iCount], STRING(pPl->pev->netname));
                iCount++;
            }
            if (iCount <= 1)
                return szOut;
            int r = RANDOM_LONG(0, iCount - 1);
            bool bBad = !strcmp(szNames[r], szName) || !strcmp(szNames[r], szAvoid);
            int iTries = 0;
            if (bBad)
            {
                do
                {
                    r = RANDOM_LONG(0, iCount - 1);
                    bBad = !strcmp(szNames[r], szName) || !strcmp(szNames[r], szAvoid);
                } while (iTries++, bBad && iTries <= 19);
            }
            HumanizeName(BOTF(pBot, bot_personality_s *, 0xa04), szNames[r], szHuman);
            for (; szIn + iSrc < pR; iDst++)
                szOut[iDst] = szIn[iSrc++];
            szOut[iDst] = 0;
            iSrc += 2;
            strcat(szOut, szHuman);
            iDst += (int)strlen(szHuman);
        }
        szOut[iDst] = 0;
        pN = strstr((char *)szIn + iSrc, "%n");
    }
    if (szIn[iSrc])
    {
        do
            szOut[iDst++] = szIn[iSrc++];
        while (szIn[iSrc]);
    }
    szOut[iDst] = 0;
    return szOut;
}

void CChatClass::GetChatTextFromTextMsg(const char *szMsg, char *szOut)
{
    if (szMsg && *szMsg && *szMsg == 2)
    {
        char szBuf[256];
        memset(szBuf, 0, sizeof(szBuf));
        strcpy(szBuf, szMsg + 1);
        int iLen = (int)strlen(szBuf);
        int i = 0;
        if (iLen != 0 && szBuf[0] && szBuf[0] != ':')
        {
            do
                i++;
            while (i < (int)strlen(szBuf) && szBuf[i] && szBuf[i] != ':');
        }
        strcpy(szOut, &szBuf[2 + i]);
        return;
    }
    *szOut = 0;
}

void CChatClass::GetSenderNameFromTextMsg(const char *szMsg, char *szOut)
{
    if (szMsg && *szMsg)
    {
        if (*szMsg == 2)
        {
            char szBuf[256];
            memset(szBuf, 0, sizeof(szBuf));
            strcpy(szBuf, szMsg + 1);
            int iLen = (int)strlen(szBuf);
            int i = 0;
            if (i < iLen && szBuf[0] && szBuf[0] != ':')
            {
                do
                    i++;
                while (i < iLen && szBuf[i] && szBuf[i] != ':' && i <= 31);
            }
            strncpy(szOut, szBuf, i);
            szOut[i] = 0;
            return;
        }
        *szOut = 0;
        return;
    }
    *szOut = 0;
}

void CChatClass::StoreChatMsg(edict_t *pEdict, const char *szText)
{
    if (!szText || !*szText)
        return;
    if (m_PrevMsg[0].szText[0] && !strcmp(szText, m_PrevMsg[0].szText))   // [OK] asm 148d85..148dbe: dup -> pula para o fim (return) o decompilado perdeu o return deste teste (mensagem repetida)
        return;
    for (int i = 4; i > 0; i--)
        m_PrevMsg[i] = m_PrevMsg[i - 1];
    m_PrevMsg[0].fTime = gpGlobals->time;
    strcpy(m_PrevMsg[0].szText, szText);
    strcpy(m_PrevMsg[0].szSender, STRING(pEdict->v.netname));
}

// ---------------------------------------------------------------- escolha de frases
void CChatClass::StoreRecentUsedSentence(CChatSentence **ppList, CChatSentence *pSentence)
{
    for (int i = 4; i > 0; i--)
        ppList[i] = ppList[i - 1];
    ppList[0] = pSentence;
}

static void AddChoice(TMultiChoice<CChatClass::CChatSentence *> *pM, CChatClass::CChatSentence *pS, short sWeight)
{
    TChoice<CChatClass::CChatSentence *> *pC = new TChoice<CChatClass::CChatSentence *>;
    pC->lo = 0;
    pC->hi = 0;
    pC->lo = pM->iTotal;
    pC->hi = sWeight + pM->iTotal;
    pC->value = pS;
    pM->pChoices->Append(pC);
    pM->iTotal += sWeight;
}

void CChatClass::MakeSentenceChoiceList(CChatSentence *pS, TMultiChoice<CChatSentence *> *pM, CChatSentence **ppRecent)
{
    if (pS->ucNumRandom > BotManager.f_d44 - 1 || pS->ucNumName > BotManager.f_d44)
        return;
    for (unsigned char i = 0; i <= 4; i++)
        if (pS == ppRecent[i] && RANDOM_LONG(1, 100) <= 80)      // frase usada ha pouco: 80% de chance de pular
            return;
    if (!pS->ucPercent)
        return;
    AddChoice(pM, pS, pS->ucPercent);
}

void CChatClass::MakeSentenceChoiceList2(CChatSentence *pS, TMultiChoice<CChatSentence *> *pM, CChatSentence **ppRecent, const char *szName)
{
    if (pS->ucNumRandom > BotManager.f_d44 - 1 || pS->ucNumName > BotManager.f_d44)
        return;
    for (unsigned char i = 0; i <= 4; i++)
        if (pS == ppRecent[i] && RANDOM_LONG(1, 100) <= 80)
            return;
    pS->szName[0] = 0;
    strcpy(pS->szName, szName);                                   // [OK] asm 1491b4..1491bf: [pS]=0; strcpy(pS, szName) guarda o nome do alvo no proprio elemento
    if (!pS->ucPercent)
        return;
    AddChoice(pM, pS, pS->ucPercent);
}

void CChatClass::MakeSentenceChoiceList3(CChatSentence *pS, TMultiChoice<CChatSentence *> *pM)
{
    if (pS->ucNumRandom > BotManager.f_d44 - 1 || pS->ucNumName > BotManager.f_d44)
        return;
    if (!pS->ucPercent)
        return;
    AddChoice(pM, pS, pS->ucPercent);
}

// Monta a lista ponderada de respostas possiveis a uma mensagem antiga: procura palavras (separadas por pontuacao),
// depois palavras (separadas por espaco) e por fim caracteres isolados (nos tipo TOKEN). Devolve 1 se achou algo.
char CChatClass::CreateResponseList(SOldChatText *pOld, TMultiChoice<CChatSentence *> *pM)
{
    char szBuf[80];
    char bFound = 0;
    memset(szBuf, 0, sizeof(szBuf));
    strcpy(szBuf, pOld->szText);

    for (int iPass = 0; iPass < 2; iPass++)
    {
        const char *szSeps = (iPass == 0) ? " ,.;:[](){}-=+*-/\\<>?!@#$%%^&\n\r\t" : " \n\r\t";
        if (iPass == 1)
            strcpy(szBuf, pOld->szText);
        char *pTok = strtok(szBuf, szSeps);
        while (pTok)
        {
            CChatNode *pNode = 0;
            for (TLink<CChatNode *> *l = m_pNormalNodes->head; l; l = l->next)
            {
                if (KeyWordIsInNodeList(l->data, pTok))
                {
                    pNode = l->data;
                    break;
                }
            }
            if (pNode)
            {
                bFound = 1;
                for (TLink<CChatSentence *> *s = pNode->pSentences->head; s; s = s->next)
                    MakeSentenceChoiceList2(s->data, pM, m_pRecentNormal, pOld->szSender);   // [OK] SOldChatText comeca pelo nome do autor
            }
            pTok = strtok(0, szSeps);
        }
    }

    // terceira passada: caracteres isolados (nos TOKEN)
    for (unsigned short i = 0; i < (unsigned short)strlen(pOld->szText) && pOld->szText[i]; i++)
    {
        CChatNode *pNode = 0;
        for (TLink<CChatNode *> *l = m_pNormalNodes->head; l; l = l->next)
        {
            if (KeyTokenIsInNodeList(l->data, pOld->szText[i]))
            {
                pNode = l->data;
                break;
            }
        }
        if (pNode)
        {
            bFound = 1;
            for (TLink<CChatSentence *> *s = pNode->pSentences->head; s; s = s->next)
                MakeSentenceChoiceList2(s->data, pM, m_pRecentNormal, pOld->szSender);
        }
    }
    return bFound;
}

// ---------------------------------------------------------------- fala dos bots
// campos do CBot usados aqui (por offset): +0xa04 personalidade, +0xc44 "quer falar", +0xc48 hora de falar, +0xc4c texto (255)
typedef TMultiChoice<CChatClass::CChatSentence *> TSentenceChoice;

static void InitChoice(TSentenceChoice *pM)
{
    pM->iTotal = 0;
    pM->pChoices = new TList<TChoice<CChatClass::CChatSentence *> *>;
}

// sorteia um valor em [0, total] e devolve a frase da faixa [lo, hi) que o contem (FindSelection); depois libera a lista
static CChatClass::CChatSentence *PickAndFreeChoice(TSentenceChoice *pM)
{
    CChatClass::CChatSentence *pSel = 0;
    int r = RANDOM_LONG(0, pM->iTotal);
    for (TLink<TChoice<CChatClass::CChatSentence *> *> *l = pM->pChoices->head; l; l = l->next)
    {
        if (r >= l->data->lo && r < l->data->hi)
        {
            pSel = l->data->value;
            break;
        }
    }
    while (pM->pChoices->head)
        delete pM->pChoices->PopFront();
    pM->pChoices->ClearLinks();
    delete pM->pChoices;
    pM->pChoices = 0;
    return pSel;
}

static void ScheduleBotMessage(CBot *pBot)
{
    BOTF(pBot, char, 0xc44) = 1;
    float fRnd = RANDOM_FLOAT(0, 5.0f);
    BOTF(pBot, float, 0xc48) = (float)(fRnd + 5.0 + gpGlobals->time);
}

static CChatClass::CChatNode *FindKeywordNode(CChatClass *pThis, TList<CChatClass::CChatNode *> *pList, const char *szKey)
{
    for (TLink<CChatClass::CChatNode *> *l = pList->head; l; l = l->next)
        if (pThis->KeyWordIsInNodeList(l->data, szKey))
            return l->data;
    return 0;
}

void CChatClass::LetBotSayAWelcomeSentence(CBot *pBot)
{
    TSentenceChoice M;
    InitChoice(&M);
    for (TLink<CChatSentence *> *l = m_pWelcomeNode->pSentences->head; l; l = l->next)
        MakeSentenceChoiceList3(l->data, &M);
    CChatSentence *pSel = PickAndFreeChoice(&M);
    if (!pSel)
        return;
    ScheduleBotMessage(pBot);
    char szName[33];
    memset(szName, 0, 32);
    strcpy(szName, STRING(pBot->pev->netname));
    char szText[256];
    memset(szText, 0, 255);
    if (pSel->bCanModify)
        MakeChatSentence(BOTF(pBot, bot_personality_s *, 0xa04), pSel->pszText, szText);
    else
        strcpy(szText, pSel->pszText);
    FillInNames(pBot, szText, (&BOTF(pBot, char, 0xc4c)), szName, (char *)STRING(pBot->pev->netname));
}

// fala espontanea: frases do no "All" da lista normal
void CChatClass::LetBotSaySomething(CBot *pBot)
{
    TSentenceChoice M;
    InitChoice(&M);
    char szOwn[33];
    memset(szOwn, 0, 32);
    strcpy(szOwn, STRING(pBot->pev->netname));
    CChatNode *pNode = FindKeywordNode(this, m_pNormalNodes, "All");
    if (pNode)
    {
        for (TLink<CChatSentence *> *l = pNode->pSentences->head; l; l = l->next)
            MakeSentenceChoiceList(l->data, &M, m_pRecentNormal);
    }
    CChatSentence *pSel = PickAndFreeChoice(&M);
    if (!pSel)
        return;
    StoreRecentUsedSentence(m_pRecentNormal, pSel);
    ScheduleBotMessage(pBot);
    char szName[33];
    memset(szName, 0, 32);
    strcpy(szName, pSel->szName[0] ? pSel->szName : STRING(pBot->pev->netname));   // [OK]
    char szText[256];
    memset(szText, 0, 255);
    if (pSel->bCanModify)
        MakeChatSentence(BOTF(pBot, bot_personality_s *, 0xa04), pSel->pszText, szText);
    else
        strcpy(szText, pSel->pszText);
    FillInNames(pBot, szText, (&BOTF(pBot, char, 0xc4c)), szName, szOwn);
}

static void BotReactToPlayer(CChatClass *pThis, CBot *pBot, CBasePlayer *pOther, TList<CChatClass::CChatNode *> *pList,
                             CChatClass::CChatSentence **ppRecent)
{
    CChatClass::CChatNode *pNode = FindKeywordNode(pThis, pList, "All");
    if (!pNode)
        return;
    TSentenceChoice M;
    InitChoice(&M);
    for (TLink<CChatClass::CChatSentence *> *l = pNode->pSentences->head; l; l = l->next)
        pThis->MakeSentenceChoiceList(l->data, &M, ppRecent);
    CChatClass::CChatSentence *pSel = PickAndFreeChoice(&M);
    if (!pSel)
        return;
    pThis->StoreRecentUsedSentence(ppRecent, pSel);
    ScheduleBotMessage(pBot);
    char szText[256];
    memset(szText, 0, 255);
    char szName[33];
    memset(szName, 0, 32);
    pThis->HumanizeName(BOTF(pBot, bot_personality_s *, 0xa04), STRING(pOther->pev->netname), szName);
    if (pSel->bCanModify)
        pThis->MakeChatSentence(BOTF(pBot, bot_personality_s *, 0xa04), pSel->pszText, szText);
    else
        strcpy(szText, pSel->pszText);
    pThis->FillInNames(pBot, szText, (&BOTF(pBot, char, 0xc4c)), szName, (char *)STRING(pBot->pev->netname));
}

void CChatClass::LetBotTaunt(CBot *pBot, CBasePlayer *pVictim)
{
    BotReactToPlayer(this, pBot, pVictim, m_pTauntNodes, m_pRecentTaunt);
}

void CChatClass::LetBotWhine(CBot *pBot, CBasePlayer *pAttacker)
{
    BotReactToPlayer(this, pBot, pAttacker, m_pWhineNodes, m_pRecentWhine);
}

template <class T> static T PickChoiceNoFree(TMultiChoice<T> *pM)
{
    int r = RANDOM_LONG(0, pM->iTotal);
    for (TLink<TChoice<T> *> *l = pM->pChoices->head; l; l = l->next)
        if (r >= l->data->lo && r < l->data->hi)
            return l->data->value;
    return 0;
}

template <class T> static void FreeChoiceList(TMultiChoice<T> *pM)
{
    if (!pM->pChoices)
        return;
    while (pM->pChoices->head)
        delete pM->pChoices->PopFront();
    pM->pChoices->ClearLinks();
    delete pM->pChoices;
    pM->pChoices = 0;
}

// Responde a uma mensagem recente (ultimos 5 segundos): cada mensagem antiga vira uma lista de respostas e recebe um peso
// (50 - 10*i, x0.1 se cita outro jogador, x1.25 se cita o proprio bot); sorteia mensagem e depois a frase.
void CChatClass::LetBotCheckForReply(CBot *pBot)
{
    TSentenceChoice aSub[5];
    for (int i = 0; i < 5; i++)
        InitChoice(&aSub[i]);
    TMultiChoice<TSentenceChoice *> M;
    M.iTotal = 0;
    M.pChoices = new TList<TChoice<TSentenceChoice *> *>;

    char szOwn[33];
    memset(szOwn, 0, 32);
    strcpy(szOwn, STRING(pBot->pev->netname));

    if (m_PrevMsg[0].szText[0] && gpGlobals->time - 5.0 < m_PrevMsg[0].fTime)
    {
        for (unsigned char i = 0; i <= 4; i++)
        {
            SOldChatText *pMsg = &m_PrevMsg[i];
            if (!pMsg->szText[0] || !(gpGlobals->time - 5.0 < pMsg->fTime) || !pMsg->szSender[0] || !strcmp(szOwn, pMsg->szSender))
                continue;
            unsigned char ucWeight = 50 - i * 10;
            for (short j = 1; j <= gpGlobals->maxClients; j++)
            {
                CBaseEntity *pPl = UTIL_PlayerByIndex(j);
                if (!UTIL_IsValidPlayer(pPl, 0, 0))
                    continue;
                char szOther[33];
                strcpy(szOther, STRING(pPl->pev->netname));
                if (strstr(pMsg->szText, szOther))
                    ucWeight = (unsigned char)(int)((double)ucWeight * 0.1);
                else if (strstr(pMsg->szText, szOwn))
                    ucWeight = (unsigned char)(int)((double)ucWeight * 1.25);
            }
            if (CreateResponseList(pMsg, &aSub[i]) && ucWeight)
            {
                TChoice<TSentenceChoice *> *pC = new TChoice<TSentenceChoice *>;
                pC->lo = M.iTotal;
                pC->hi = (short)ucWeight + M.iTotal;
                pC->value = &aSub[i];
                M.pChoices->Append(pC);
                M.iTotal += ucWeight;
            }
        }
    }

    TSentenceChoice *pSub = PickChoiceNoFree(&M);
    FreeChoiceList(&M);
    CChatSentence *pSel = 0;
    if (pSub)
        pSel = PickChoiceNoFree(pSub);
    if (pSel)
    {
        StoreRecentUsedSentence(m_pRecentNormal, pSel);
        BOTF(pBot, char, 0xc44) = 1;
        BOTF(pBot, float, 0xc48) = RANDOM_FLOAT(1.0f, 2.5f) + gpGlobals->time;
        BOTF(pBot, float, 0xd4c) = RANDOM_FLOAT(10.0f, 20.0f) + BOTF(pBot, float, 0xd4c);
        char szName[33];
        memset(szName, 0, 32);
        strcpy(szName, pSel->szName[0] ? pSel->szName : STRING(pBot->pev->netname));
        char szText[256];
        memset(szText, 0, 255);
        if (pSel->bCanModify)
            MakeChatSentence(BOTF(pBot, bot_personality_s *, 0xa04), pSel->pszText, szText);
        else
            strcpy(szText, pSel->pszText);
        FillInNames(pBot, szText, (&BOTF(pBot, char, 0xc4c)), szName, szOwn);
    }
    for (int i = 4; i >= 0; i--)
        FreeChoiceList(&aSub[i]);
}

// ---------------------------------------------------------------- arquivo de frases (esf_bot_chat.txt)
// Formato: secoes [bot_welcome] [bot_chat] [bot_taunt] [bot_whine]; dentro de cada uma, linhas "keyword a b c...",
// "keyword2 ...", "keytoken x y ..." definem as chaves e as linhas entre { } sao as frases (ate 6 chaves por linha).
extern void BuildBotFileName(char *szOut, const char *szDir, const char *szFile);   // [OK] asm 16d090: BuildBotFileName__FPcN20 assinatura (funcao livre)

void CChatClass::ReadChatFile(void)
{
    static char server_cmd[256];                 // [OK] asm 144c64: lea [ebx+0x11ca4] = 0x225780 = server_cmd.2781 buffer estatico do binario (server_cmd.2781), so e preenchido
    char szFile[256];
    char szSentence[80];
    char szLine[84];
    char szLineCopy[84];
    char szKeys[6][64];
    char szTokens[6];
    int iSection = 4;                            // 0 welcome, 1 chat, 2 whine, 3 taunt, 4 = nenhuma
    int iKeyType = 3;                            // 0 keyword, 1 keyword2, 2 keytoken, 3 = ainda nenhum
    int bInBlock = 0;

    memset(szSentence, 0, sizeof(szSentence));
    for (int i = 0; i <= 4; i++)                 // [OK] zera as frases recentes
    {
        m_pRecentNormal[i] = 0;
        m_pRecentWhine[i] = 0;
        m_pRecentTaunt[i] = 0;
    }
    for (int i = 0; i <= 5; i++)
    {
        szKeys[i][0] = 0;
        szTokens[i] = 0;
    }

    BuildBotFileName(szFile, "esf_bot_chat.txt", 0);
    g_engfuncs.pfnServerPrint("Reading bot_chat file... ");
    FILE *f = fopen(szFile, "r");
    if (!f)
    {
        g_engfuncs.pfnServerPrint("file not found\n");
        return;
    }

    while (f)
    {
        // ---- le uma linha: ignora espacos iniciais, troca TAB por espaco, junta espacos repetidos
        int n = 0;
        szLine[0] = 0;
        int c;
        while (1)
        {
            c = fgetc(f);
            if (c == 9 || c == 32)
                continue;
            if (c == 10 || c == EOF)
                break;
            if (c == 13)
            {
                c = fgetc(f);
                break;
            }
            while (1)
            {
                if (c == 9)
                    c = 32;
                szLine[n] = (char)c;
                c = fgetc(f);
                if (szLine[n] == 32 && c == 32)
                {
                    do
                        c = fgetc(f);
                    while (szLine[n] == 32 && c == 32);
                }
                if (n < 78)                       // [OK] asm 144c03: original faz inc sem limite (overflow possivel); aqui limitado a 78 de proposito (desvio documentado) o binario nao limita o tamanho da linha
                    n++;
                if (c == EOF)
                    break;
                if (c == 13)
                {
                    c = fgetc(f);
                    goto LineDone;
                }
                if (c == 10)
                    break;
            }
            break;
        }
    LineDone:
        if (c == EOF)
        {
            fclose(f);
            f = 0;
        }
        szLine[n] = 0;
        strcpy(server_cmd, szLine);
        strcat(server_cmd, "\n");
        strcpy(szLineCopy, szLine);

        strtok(szLine, " ,");
        char *pTok[6];
        for (int i = 0; i < 6; i++)
            pTok[i] = strtok(0, " ,");

        if (szLineCopy[0] == '#' || !szLineCopy[0])
            continue;
        if (!strcmp(szLineCopy, "[bot_welcome]")) { iSection = 0; continue; }
        if (!strcmp(szLineCopy, "[bot_chat]"))    { iSection = 1; continue; }
        if (!strcmp(szLineCopy, "[bot_taunt]"))   { iSection = 3; continue; }
        if (!strcmp(szLineCopy, "[bot_whine]"))   { iSection = 2; continue; }
        if (iSection == 4)
            continue;
        if (szLineCopy[0] == '{') { bInBlock = 1; continue; }
        if (szLineCopy[0] == '}') { bInBlock = 0; continue; }

        if (!strncasecmp(szLineCopy, "keyword", 7) || !strncasecmp(szLineCopy, "keyword2", 8))
        {
            for (int i = 0; i <= 5; i++)
                szKeys[i][0] = 0;
            iKeyType = !strncasecmp(szLineCopy, "keyword2", 8);
            for (int i = 0; i < 6; i++)
            {
                if (pTok[i] && *pTok[i])
                {
                    strncpy(szKeys[i], pTok[i], 63);
                    szKeys[i][63] = 0;
                }
            }
        }
        else if (!strncasecmp(szLineCopy, "keytoken", 8))
        {
            for (int i = 0; i <= 5; i++)
                szTokens[i] = 0;
            iKeyType = 2;
            for (int i = 0; i < 6; i++)
                if (pTok[i] && *pTok[i])
                    szTokens[i] = *pTok[i];
        }
        else
        {
            if (!bInBlock)
                continue;
            strncpy(szSentence, szLineCopy, 79);
            szSentence[79] = 0;
            int iLen = (int)strlen(szSentence);
            if (iLen > 0 && szSentence[iLen - 1] == 10)
                szSentence[iLen - 1] = 0;
            if (iKeyType == 3)
                iKeyType = 0;
            if (iSection == 0)
                m_pWelcomeNode->AddSentence(szSentence);
            else if (iSection == 1)
            {
                if ((unsigned int)iKeyType <= 1)
                {
                    if (!szKeys[0][0])
                        strcpy(szKeys[0], "All");
                    AddNormalChatSentence(szSentence, szKeys[0], (EKeyType)iKeyType);
                    for (int i = 1; i <= 5; i++)
                        if (szKeys[i][0])
                            AddNormalChatSentence(szSentence, szKeys[i], (EKeyType)iKeyType);
                }
                else
                {
                    if (!szTokens[0])
                        szTokens[0] = 32;
                    AddNormalChatSentence(szSentence, &szTokens[0], (EKeyType)iKeyType);
                    for (int i = 1; i <= 5; i++)
                        if (szTokens[i])
                            AddNormalChatSentence(szSentence, &szTokens[i], (EKeyType)iKeyType);
                }
            }
            else if (iSection == 3)
            {
                if (!szKeys[0][0])
                    strcpy(szKeys[0], "All");
                AddTauntChatSentence(szSentence, "All", (EKeyType)iKeyType);
            }
            else if (iSection == 2)
            {
                if (!szKeys[0][0])
                    strcpy(szKeys[0], "All");
                AddWhineChatSentence(szSentence, "All", (EKeyType)iKeyType);
            }
        }
    }
    g_engfuncs.pfnServerPrint("done\n");
}
