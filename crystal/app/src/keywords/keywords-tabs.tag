<keywords-tab-wipo class="keywords-tab-wipo">
    <div class="card-content" style="padding-top: 1em;">
        <div class="row">
            <div class="mt-4 mb-4 col s12 primaryButtons">
                <button type="button" 
                        class="btn btn-primary"
                        onclick={onWipoSearch}>{_("kw.wipoExtraction")}</button>
            </div>
        </div>
    </div>

    <script>
        this.mixin("feature-child")

        onWipoSearch() {
            Dispatcher.trigger("FEATURE_TOOLBAR_SHOW_OPTIONS", null)
            this.store.data.do_wipo = true
            this.store.data.ktab = "wipo"
            this.store.resetSearchAndAddToHistory({
                w_page: 1,
                onlywipo: true,
                ref_corpname: this.data.ref_corpname
            })
        }
    </script>
</keywords-tab-wipo>

<keywords-tab-about>
    <external-text text="kw_about"></external-text>
</keywords-tab-about>

<keywords-tabs>
    <ui-tabs ref="tabs"
            class="searchTabs"
            tabs={tabs}
            active={store.data.tab}
            on-tab-change={onTabChange}>
    </ui-tabs>

    <script>
        require('./keywords-tab-basic.tag')
        require('./keywords-tab-advanced.tag')
        require('./keywords-tab-biterms.tag')
        const {Auth} = require('core/Auth.js')
        const {AppStore} = require('core/AppStore.js')

        this.mixin("feature-child")

        this.tabs = [ {
            tabId: "basic",
            labelId: "basic",
            tag: "keywords-tab-basic"
        }, {
            tabId: "advanced",
            labelId: "advanced",
            tag: "keywords-tab-advanced"
        }, {
            tabId: "biterms",
            labelId: "biterms",
            tag: "keywords-tab-biterms"
        }, {
            tabId: "about",
            labelId: "learn",
            tag: "keywords-tab-about",
            icon: "school"
        }]
        if (Auth.isWIPO()) {
            this.tabs.splice(3, 0, {
                tabId: "wipo",
                labelId: "kw.wipo",
                tag: "keywords-tab-wipo"
            })
        }    
        let corpus = AppStore.getActualCorpus()      
        if (window.config.NO_CA || AppStore.data.compRefCorpList.length == 1) {
            this.tabs.splice(0, 1)
            this.store.data.tab = "advanced"
        }

        onTabChange(tabId) {
            if(isFun(this.opts.onTabChange)){
                this.opts.onTabChange(tabId)
            } else{
                this.store.data.tab = tabId
                this.store.updateUrl()
            }
        }
    </script>
</keywords-tabs>
