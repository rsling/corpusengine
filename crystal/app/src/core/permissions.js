const {Auth} = require("core/Auth.js")
const {AppStore} = require("core/AppStore.js")


class PermissionsClass{
    constructor(){
        Dispatcher.on("AUTH_LOGIN", this.refresh.bind(this))
        Dispatcher.on("ON_LOGIN_AS_DONE", this.refresh.bind(this))
        AppStore.on("corpusChanged", this.refresh.bind(this))
        AppStore.on("corpusStatusChanged", this.refresh.bind(this))

        this.refresh()
    }

    refresh(){
        let isSU = Auth.isSuperUser()
        let isFA = Auth.isFullAccount()
        let isA = Auth.isAnonymous()
        let hasSkE = !window.config.NO_SKE
        let hasCA = !window.config.NO_CA
        let RO = window.config.READ_ONLY
        let corpus = AppStore.getActualCorpus()
        let canM = corpus && corpus.user_can_manage
        let canU = corpus && corpus.user_can_upload
        let hasSkELicence = Auth.hasSkeLicence()
        let CA = hasCA && !RO && isFA && hasSkELicence

        window.permissions = {
            'wordsketch':            hasSkE,
            'sketchdiff':            hasSkE,
            'thesaurus':             hasSkE,
            'concordance':           true,
            'parconcordance':        true,
            'wordlist':              true,
            'ngrams':                hasSkE,
            'keywords':              true,
            'trends':                true,
            'tta':                   true,
            'biterms':               hasSkE,
            'ocd':                   !isA && !RO && hasSkE,

            'ca':                    !RO && !isA && hasSkELicence,
            'ca-create':             CA,
            'ca-create-content':     CA && canM,
            'ca-create-compile':     CA && canM,
            'ca-compile':            CA && canU,
            'ca-alignment':          CA,
            'ca-upload-aligned':     CA,
            'ca-upload-nonaligned':  CA,
            'ca-settings-aligned':   CA,
            'ca-compile-nonaligned': CA,
            'ca-compile-aligned':    CA,
            'ca-add-content':        CA && canU,
            'ca-browse':             CA && canU,
            'ca-share':              CA && canM,
            'ca-subcorpora':         !RO && !isA && hasSkELicence,
            'ca-logs':               isSU && CA,
            'ca-config':             isFA && !RO && hasCA && canM,

            'bgjobs':                !isA && hasSkELicence, // IP auth ?
            'my':                    !RO && hasCA && !isA && hasSkELicence, // IP auth ?
            'my-grammars':           !RO && hasCA && !isA && hasSkELicence,
            'compare-corpora':       hasCA // TODO -> to bonito
        }
    }
}

new PermissionsClass()
