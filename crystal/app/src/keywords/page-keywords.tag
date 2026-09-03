<page-keywords class="page-keywords {store.data.showresults ? 'showResults' : ''}">
    <main class="page-keywords" id="maincontent" tabindex="-1">
    <div if={outdatedTerms && !hasAnnotations}
            class="card-panel background-color-blue-100 center-align outdatedTermsWarning">
        <h4>{_("db.toCompileTitle")}</h4>
        <div class="mb-4">{_("outdatedTerms")}</div>
        <a href="#ca-compile?run=1"
                class="btn btn-primary" role="button">{_("ca.recompile")}</a>
    </div>


    <virtual if={!outdatedTerms}>
        <div if={store.showUpgradeTagsetWarning}
                class="card-panel background-color-blue-100">
            <i class="material-icons notranslate right material-clickable"
                    onclick={closeUpgradeTagsetWarning} role="button" tabindex="0"
                    onkeydown={SkE.activateOnKey} aria-label={_("close")}>close</i>
            <b>{_("ca.shouldUpgrade")}</b><br>
            <span class="mr-4">
                {_("outdatedTagset")}
            </span>
            <button type="button" 
                    class="btn btn-primary"
                    onclick={onUpgradeClick}>{_("upgrade")}</button>
        </div>
        <div if={store.showRecompileWarning && !hasAnnotations}
                class="card-panel background-color-blue-100">
            <i class="material-icons notranslate right material-clickable"
                    onclick={closeRecompileWarning} role="button" tabindex="0"
                    onkeydown={SkE.activateOnKey} aria-label={_("close")}>close</i>
            <b>{_("recompileCorpus")}</b><br>
            <span class="mr-4">
                {_("outdatedTermdef")}
            </span>
            <button type="button" 
                    class="btn btn-primary"
                    onclick={onUpgradeTermdefClick}>{_("ca.recompile")}</button>
        </div>
        <div if={!store.data.showresults}
                class="tabsWrapper">
            <div id="keywordsform"
                class="form card mt-0 mt-2">
                <keywords-tabs></keywords-tabs>
            </div>
            <a href="{window.config.URL_OCT}"
                    class="octAd"
                    target="_blank">
                <img src="{window.config.CDN_URL_PREFIX}images/oct_ad.svg" alt="OneClick Terms"/>
            </a>
        </div>
        <div class="content" if={store.data.showresults && store.data.ktab != "biterms"}>
            <keywords-result-options ref="options"></keywords-result-options>
            <keywords-result ref="results"></keywords-result>
        </div>
        <div class="content" if={store.data.showresults && store.data.ktab == "biterms"}>
            <keywords-result-biterms-options ref="btoptions"></keywords-result-biterms-options>
            <biterms-result ref="bitermsResults"></biterms-result>
        </div>
    </virtual>

    <script>
        require("./keywords-tabs.tag")
        require("./keywords-tab-advanced.tag")
        require('./keywords-result-view.tag')
        require("./keywords-result-options.tag")
        require("./keywords-result-biterms-options.tag")
        require('./keywords-result-biterms-view.tag')
        require("./keywords-result.tag")
        require("./keywords-result-biterms.tag")
        require('common/result-info/result-info.tag')
        require('./keywords.scss')

        const {KeywordsStore} = require("./keywordsstore.js")
        const {AppStore} = require('core/AppStore.js')
        const {CAStore} = require("ca/castore.js")
        const {AnnotationStore} = require("annotation/annotstore.js")

        this.store = KeywordsStore
        this.data = KeywordsStore.data
        this.store.pageTag = this
        this.hasAnnotations = true

        updateAttributes(){
            if (AppStore.data.corpus.hasAnnotations != null)
                this.hasAnnotations = AppStore.data.corpus.hasAnnotations
            this.outdatedTerms = this.store.corpus.user_can_manage
                    && !!this.store.corpus.termdef
                    && isDef(this.store.corpus.terms_compiled)
                    && !this.store.corpus.terms_compiled
        }
        this.updateAttributes()

        onUpgradeTermdefClick(){
            CAStore.upgradeTermDef().xhr.always(() => {
                Dispatcher.trigger("ROUTER_GO_TO", "ca-compile")
            })
        }

        onUpgradeClick(){
            CAStore.upgradeTagset().xhr.always(() => {
                Dispatcher.trigger("ROUTER_GO_TO", "ca-compile")
            })
        }

        closeRecompileWarning(){
            this.store.showRecompileWarning = false
        }

        closeUpgradeTagsetWarning(){
            this.store.showUpgradeTagsetWarning = false
        }

        this.on("update", this.updateAttributes)

        this.on("mount", () => {
            if(!this.store.hasBeenLoaded && this.data.showresults){
                this.store.search()
            }
            AnnotationStore.on("ANNOTATIONS_UPDATED", this.updateAttributes)
        })

        this.on("unmount", () => {
            AnnotationStore.off("ANNOTATIONS_UPDATED", this.updateAttributes)
        })
    </script>
    </main>
</page-keywords>
