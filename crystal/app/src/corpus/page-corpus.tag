<page-corpus class="page-corpus">
    <main class="page-corpus" id="maincontent" tabindex="-1">
    <introduction if={!skipWizard && isFullAccount && !noSkeNoCa}></introduction>
    <div class="pt2">
        <div class="form card mt-0">
            <ui-tabs if={!noSkeNoCa}
                    name="corpus-tabs"
                    tabs={tabs}
                    active={tab}
                    on-tab-change={onTabChange}>
            </ui-tabs>
            <corpus-tab-advanced if={noSkeNoCa}></corpus-tab-advanced>
        </div>
    </div>

    <script>
        require("./page-corpus.scss")
        require("./corpus-tab-basic.tag")
        require("./corpus-tab-advanced.tag")
        require("./corpus-tab-my.tag")
        require("./corpus-tab-shared.tag")
        require("./corpus-tab-ignored.tag")
        require("./introduction.tag")
        const {UserDataStore} = require("core/UserDataStore.js")
        const {CorpusStore} = require("corpus/CorpusStore.js")
        const {AppStore} = require("core/AppStore.js")
        const {Auth} = require("core/Auth.js")

        this.noSkeNoCa = window.config.NO_SKE || window.config.NO_CA
        this.skipWizard = true
        this.isFullAccount = Auth.isFullAccount()
        this.languageCount = AppStore.get("languageList").length
        this.tab = CorpusStore.get("tab")
        this.updateTabs = () => {
            this.tab = CorpusStore.get("tab") || this.tab
            let tabs = [{
                tabId: "basic",
                labelId: "basic",
                tag: "corpus-tab-basic"
            }, {
                tabId: "advanced",
                labelId: "advanced",
                tag: "corpus-tab-advanced"
            }, {
                tabId: "shared",
                labelId: "cp.shared",
                tag: "corpus-tab-shared"
            }]
            if(!Auth.isSiteLicenceMember()){
                tabs.splice(2, 0, {
                    tabId: "my",
                    labelId: "cp.my",
                    tag: "corpus-tab-my"
                })
            } else if(this.tab == "my"){
                this.tab = "basic"
            }
            let ignored = UserDataStore.getGlobalData("ignoredSharedCorpora") || []
            if(!Array.isArray(ignored)){
                ignored = []
            }
            if(ignored.length){
                tabs.push({
                    tabId: "ignored",
                    labelId: "cp.ignored",
                    tag: "corpus-tab-ignored"
                })
            }
            this.tabs = tabs
            if(!ignored.length && this.tab == "ignored"){
                this.tab = "shared"
                CorpusStore.changeTab(this.tab)
            }
            if(this.tabs.findIndex(t => t.tabId == this.tab) == -1){
                this.tab = this.tabs[0].tabId
                CorpusStore.changeTab(this.tab)
            }
            this.update()
        }
        this.updateTabs()

        onTabChange(tabId){
            this.tab = tabId
            CorpusStore.changeTab(tabId)
            this.update()
            $(".fuzzy-input:visible input").focus()
        }

        updateIntro() {
            this.skipWizard = UserDataStore.data.globaLoaded
                    ? UserDataStore.data.global.skipWizard
                    : true
            this.update()
        }

        this.on("mount", () => {
            UserDataStore.on("globalChange", this.updateIntro)
            UserDataStore.on("globalChange", this.updateTabs)
        })

        this.on("unmount", () => {
            UserDataStore.off("globalChange", this.updateIntro)
            UserDataStore.off("globalChange", this.updateTabs)
        })
    </script>
    </main>
</page-corpus>
