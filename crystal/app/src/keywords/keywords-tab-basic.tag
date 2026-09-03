<keywords-tab-basic class="keywords-tab-basic">
    <div class="card-content">
        <div>
            <div class="row">
                {_("kw.text4")}
            </div>
            <div class="row pl-10 mt-4">
                <p class="mb-2">
                    <b>{_("keywords")}</b>
                    {_("kw.text2")}
                </p>
                <p class="mb-2">
                    <b>{_("terms")}</b>
                    {_("kw.text3")}
                </p>
                <p>
                    <b>{_("ngrams")}</b>
                    {_("kw.textNgrams")}
                </p>
            </div>
        </div>
        <div if={store.corpus.preloaded} style="padding-top: 2em;">
            <div class="row"><b>{_("kw.prelCorpWarnTitle")}</b><br />
            {_("kw.prelCorpWarnText")}</div>
            <div class="primaryButtons" style="padding-top: 1em;">
                <button type="button" 
                        id="btnGoBasic"
                        class="btn btn-primary"
                        onclick={initAndRun}>
                    {_("kw.prelCorpWarnOK")}
                </button>
            </div>
        </div>
        <div class="primaryButtons" style="padding-top: 1em;">
            <button type="button" 
                    if={!store.corpus.preloaded}
                    disabled={!isRefCorpusLoaded}
                    id="btnGoBasic"
                    class="btn btn-primary"
                    onclick={initAndRun}>{_("go")}</button>
        </div>
    </div>

    <script>
        this.mixin("feature-child")
        const {AppStore} = require("core/AppStore.js")
        const {Auth} = require('core/Auth.js')

        this.isRefCorpusLoaded = false
        this.attr = AppStore.getAttributeByName("lemma") ? "lemma" : "word"
        this.termsAvailable = false
        this.icaseAvailable = false


        initAndRun() {
            this.store.data.do_wipo = Auth.isWIPO()
            this.store.resetSearchAndAddToHistory({
                ref_corpname: this.store.corpus.refKeywordsCorpname || "",
                k_page: 1,
                k_attr: this.attr,
                n_attr: this.attr,
                onlywipo: false,
                usekeywords: true,
                useterms: this.termsAvailable,
                usengrams: !this.termsAvailable,
                closeFeatureToolbar: true,
                k_icase: this.icaseAvailable,
                n_icase: this.icaseAvailable,
                t_icase: this.icaseAvailable
            })
        }

        selectAttr(refCorpAttributes) {
            if (AppStore.getAttributeByName("lemma") && refCorpAttributes.some(attr => attr.name === "lemma")) {
                return "lemma"
            }
            else if (AppStore.getAttributeByName("lc") && refCorpAttributes.some(attr => attr.name === "lc")) {
                return "lc"
            }
            else return 'word'
        }

        checkIcaseSupport(refCorpusAttributes) {
            if (!AppStore.data.corpus.attributes) {
                return false
            }

            let attributes = AppStore.data.corpus.attributes.filter(attr1 =>
                    refCorpusAttributes.some(attr2 => attr2.name === attr1.name)
                )
            let currentAttr = attributes.find(attr => attr.name === this.attr)
            return currentAttr.lcFrom !== "" || attributes.some(item => item.lcFrom === this.attr)
        }

        onRefCorpusLoaded(refCorpusInfo){
            this.isRefCorpusLoaded = true
            this.attr = this.selectAttr(refCorpusInfo.attributes)
            this.termsAvailable = refCorpusInfo.terms_compiled && !!this.store.corpus.termdef
            this.icaseAvailable = this.checkIcaseSupport(refCorpusInfo.attributes)
            this.update()
        }

        this.on("mount", () => {
            AppStore.loadAnyCorpus(this.store.corpus.refKeywordsCorpname)
            Dispatcher.on("ANY_CORPUS_LOADED", this.onRefCorpusLoaded.bind(this))
        })

        this.on("unmount", () => {
            Dispatcher.off("ANY_CORPUS_LOADED", this.onRefCorpusLoaded.bind(this))
        })
    </script>
</keywords-tab-basic>
