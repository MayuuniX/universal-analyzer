#include "i18n.h"

static int g_lang = 0;

static const char *tbl[I18N_NLANG][S_COUNT] = {
/* 0 — English */
{
    [S_TITLE]="Universal Analyzer", [S_SCAN]="Scan", [S_ABOUT]="About",
    [S_SETTINGS]="Settings", [S_EXIT]="Exit", [S_PROJECTS]="Projects",
    [S_NO_PROJECTS]="No projects found", [S_CLICK_PROJECT]="Click a project to inspect",
    [S_ABOUT_TITLE]="About Universal Analyzer", [S_CREATOR]="Creator",
    [S_USAGE]="Usage", [S_WHAT_IT_DOES]="What it does",
    [S_THEME]="Theme", [S_LANGUAGE]="Language", [S_CLOSE]="Close", [S_APPLY]="Apply",
    [S_CPU]="CPU", [S_RAM]="RAM", [S_NETWORK]="Network", [S_ONLINE]="Online",
    [S_OFFLINE]="Offline", [S_COMPONENTS]="Components", [S_VERDICT]="Verdict",
    [S_SOURCE]="Source", [S_CONFIG]="Config", [S_DOC]="Docs", [S_IMAGE]="Images",
    [S_MEDIA]="Media", [S_ARCHIVE]="Archives", [S_BINARY]="Binaries",
    [S_DATA]="Data", [S_OTHER]="Other", [S_CONFIDENCE]="Confidence",
    [S_SCAN_ROOT]="Root", [S_SCAN_DONE]="Scan complete", [S_LOADING]="Loading...",
    [S_TOTAL_FILES]="Files", [S_TOTAL_DIRS]="Dirs", [S_PRIMARY_LANG]="Primary language",
    [S_LANG_EN]="English", [S_LANG_ZU]="Zulu", [S_LANG_ZH]="Chinese",
    [S_LANG_PT]="Portuguese", [S_LANG_SN]="Shona"
},
/* 1 — Zulu */
{
    [S_TITLE]="Uhlaziyo Lwendalo Yonke", [S_SCAN]="Skena", [S_ABOUT]="Mayelana",
    [S_SETTINGS]="Izilungiselelo", [S_EXIT]="Phuma", [S_PROJECTS]="Amaphrojekthi",
    [S_NO_PROJECTS]="Awekho amaphrojekthi atholakele", [S_CLICK_PROJECT]="Chofoza iphrojekthi",
    [S_ABOUT_TITLE]="Mayelana nohlaziyo", [S_CREATOR]="Umbhali",
    [S_USAGE]="Ukusetshenziswa", [S_WHAT_IT_DOES]="Okwenzayo",
    [S_THEME]="Itimu", [S_LANGUAGE]="Ulimi", [S_CLOSE]="Vala", [S_APPLY]="Faka",
    [S_CPU]="CPU", [S_RAM]="RAM", [S_NETWORK]="Inethiwekhi", [S_ONLINE]="Kuxhunyiwe",
    [S_OFFLINE]="Akuxhunyiwe", [S_COMPONENTS]="Izingxenye", [S_VERDICT]="Isinqumo",
    [S_SOURCE]="Umthombo", [S_CONFIG]="Ukulungiselela", [S_DOC]="Amadokhumenti",
    [S_IMAGE]="Izithombe", [S_MEDIA]="Imidiya", [S_ARCHIVE]="Ama-akhivi",
    [S_BINARY]="Ama-binary", [S_DATA]="Idatha", [S_OTHER]="Okunye",
    [S_CONFIDENCE]="Ukuqiniseka", [S_SCAN_ROOT]="Isiqu", [S_SCAN_DONE]="Kuqediwe",
    [S_LOADING]="Iyafaka...", [S_TOTAL_FILES]="Amafayili", [S_TOTAL_DIRS]="Iziqondisi",
    [S_PRIMARY_LANG]="Ulimi oluphambili", [S_LANG_EN]="IsiNgisi", [S_LANG_ZU]="IsiZulu",
    [S_LANG_ZH]="IsiShayina", [S_LANG_PT]="IsiPutukezi", [S_LANG_SN]="IsiShona"
},
/* 2 — Chinese */
{
    [S_TITLE]="通用分析器", [S_SCAN]="扫描", [S_ABOUT]="关于",
    [S_SETTINGS]="设置", [S_EXIT]="退出", [S_PROJECTS]="项目",
    [S_NO_PROJECTS]="未找到项目", [S_CLICK_PROJECT]="点击项目以检查",
    [S_ABOUT_TITLE]="关于通用分析器", [S_CREATOR]="创建者",
    [S_USAGE]="用法", [S_WHAT_IT_DOES]="功能",
    [S_THEME]="主题", [S_LANGUAGE]="语言", [S_CLOSE]="关闭", [S_APPLY]="应用",
    [S_CPU]="处理器", [S_RAM]="内存", [S_NETWORK]="网络", [S_ONLINE]="在线",
    [S_OFFLINE]="离线", [S_COMPONENTS]="组件", [S_VERDICT]="结论",
    [S_SOURCE]="源代码", [S_CONFIG]="配置", [S_DOC]="文档",
    [S_IMAGE]="图像", [S_MEDIA]="媒体", [S_ARCHIVE]="归档",
    [S_BINARY]="二进制", [S_DATA]="数据", [S_OTHER]="其他",
    [S_CONFIDENCE]="置信度", [S_SCAN_ROOT]="根目录", [S_SCAN_DONE]="扫描完成",
    [S_LOADING]="加载中...", [S_TOTAL_FILES]="文件", [S_TOTAL_DIRS]="目录",
    [S_PRIMARY_LANG]="主要语言", [S_LANG_EN]="英语", [S_LANG_ZU]="祖鲁语",
    [S_LANG_ZH]="中文", [S_LANG_PT]="葡萄牙语", [S_LANG_SN]="绍纳语"
},
/* 3 — Portuguese */
{
    [S_TITLE]="Analisador Universal", [S_SCAN]="Escanear", [S_ABOUT]="Sobre",
    [S_SETTINGS]="Configurações", [S_EXIT]="Sair", [S_PROJECTS]="Projetos",
    [S_NO_PROJECTS]="Nenhum projeto encontrado", [S_CLICK_PROJECT]="Clique em um projeto",
    [S_ABOUT_TITLE]="Sobre o Analisador", [S_CREATOR]="Criador",
    [S_USAGE]="Uso", [S_WHAT_IT_DOES]="O que faz",
    [S_THEME]="Tema", [S_LANGUAGE]="Idioma", [S_CLOSE]="Fechar", [S_APPLY]="Aplicar",
    [S_CPU]="CPU", [S_RAM]="RAM", [S_NETWORK]="Rede", [S_ONLINE]="Online",
    [S_OFFLINE]="Offline", [S_COMPONENTS]="Componentes", [S_VERDICT]="Veredito",
    [S_SOURCE]="Código", [S_CONFIG]="Configuração", [S_DOC]="Documentos",
    [S_IMAGE]="Imagens", [S_MEDIA]="Mídia", [S_ARCHIVE]="Arquivos",
    [S_BINARY]="Binários", [S_DATA]="Dados", [S_OTHER]="Outros",
    [S_CONFIDENCE]="Confiança", [S_SCAN_ROOT]="Raiz", [S_SCAN_DONE]="Concluído",
    [S_LOADING]="Carregando...", [S_TOTAL_FILES]="Arquivos", [S_TOTAL_DIRS]="Pastas",
    [S_PRIMARY_LANG]="Linguagem principal", [S_LANG_EN]="Inglês", [S_LANG_ZU]="Zulu",
    [S_LANG_ZH]="Chinês", [S_LANG_PT]="Português", [S_LANG_SN]="Shona"
},
/* 4 — Shona */
{
    [S_TITLE]="Ongorora Wese", [S_SCAN]="Ongorora", [S_ABOUT]="Nezve",
    [S_SETTINGS]="Zvirongwa", [S_EXIT]="Buda", [S_PROJECTS]="Mapurojekiti",
    [S_NO_PROJECTS]="Hapana mapurojekiti", [S_CLICK_PROJECT]="Dzvanya purojekiti",
    [S_ABOUT_TITLE]="Nezve Ongorora", [S_CREATOR]="Musiki",
    [S_USAGE]="Kushandisa", [S_WHAT_IT_DOES]="Zvainoita",
    [S_THEME]="Mavara", [S_LANGUAGE]="Mutauro", [S_CLOSE]="Vhara", [S_APPLY]="Isa",
    [S_CPU]="CPU", [S_RAM]="RAM", [S_NETWORK]="Netiweki", [S_ONLINE]="Pamhepo",
    [S_OFFLINE]="Kunze", [S_COMPONENTS]="Zvikamu", [S_VERDICT]="Mhedzisiro",
    [S_SOURCE]="Sosi", [S_CONFIG]="Gadziriro", [S_DOC]="Mapepa",
    [S_IMAGE]="Mifananidzo", [S_MEDIA]="Midhiya", [S_ARCHIVE]="Akhaivhi",
    [S_BINARY]="Bhainari", [S_DATA]="Data", [S_OTHER]="Zvimwe",
    [S_CONFIDENCE]="Ruvimbo", [S_SCAN_ROOT]="Mudzi", [S_SCAN_DONE]="Kwapera",
    [S_LOADING]="Kurodha...", [S_TOTAL_FILES]="Mafaira", [S_TOTAL_DIRS]="Madhairekitori",
    [S_PRIMARY_LANG]="Mutauro mukuru", [S_LANG_EN]="Chirungu", [S_LANG_ZU]="Zulu",
    [S_LANG_ZH]="Chinese", [S_LANG_PT]="Portuguese", [S_LANG_SN]="Shona"
}
};

void i18n_set(int lang) { if (lang >= 0 && lang < I18N_NLANG) g_lang = lang; }
int  i18n_lang(void)    { return g_lang; }

const char *i18n(I18nKey k) {
    if (k < 0 || k >= S_COUNT) return "";
    const char *v = tbl[g_lang][k];
    return v ? v : tbl[0][k];
}

const char *i18n_lang_name(int lang) {
    static const char *names[I18N_NLANG] = { "English", "isiZulu", "中文", "Português", "chiShona" };
    if (lang < 0 || lang >= I18N_NLANG) return "?";
    return names[lang];
}
