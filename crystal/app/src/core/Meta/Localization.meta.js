const LocalizationMeta = {
    default: "en",
    langs: [{
        id: 'en',
        label: 'English',
        labelEn: 'English'
    }, {
        id: 'fr',
        label: 'français',
        labelEn: 'French'
    }, {
        id: 'es',
        label: 'español',
        labelEn: 'Spanish'
    }, {
        id: 'cs',
        label: 'čeština',
        labelEn: 'Czech'
    }, {
        id: 'crh',
        label: 'qırımtatar tili',
        labelEn: 'Crimean Tatar'
    }, {
        id: 'ar',
        label: 'العربية',
        labelEn: 'Arabic',
        dir: 'rtl'
    }, {
        id: 'fa',
        label: 'فارسی',
        labelEn: 'Persian',
        dir: 'rtl'
    }, {
        id: 'de',
        label: 'Deutsch',
        labelEn: 'German'
    }, {
        id: 'it',
        label: 'Italiano',
        labelEn: 'Italian'
    }, {
        id: 'ja',
        label: '日本語',
        labelEn: 'Japanese'
    }, {
        id: 'pl',
        label: 'Polski',
        labelEn: 'Polish'
    }, {
        id: 'sr',
        label: 'српски (ћирилица)',
        labelEn: 'Serbian'
    }, {
        id: 'sl',
        label: 'Slovenščina',
        labelEn: 'Slovenian'
    }, {
        id: 'ga',
        label: 'Gaeilge',
        labelEn: 'Irish'
    }, {
        id: 'nko',
        label: 'ߒߞߏ',
        labelEn: 'Nko',
        dir: 'rtl'
    }, {
        id: 'uk',
        label: 'украї́нська мо́ва',
        labelEn: 'Ukrainian'
    }, {
        id: 'zh-hans',
        label: '中文',
        labelEn: 'Chinese'
    }]
}

const GetLangMeta = function(langId){
    let lang = LocalizationMeta.langs.find(function(lang) {
        return lang.id == langId.toLowerCase()
    })
    return lang || null;
}

export {LocalizationMeta, GetLangMeta}
