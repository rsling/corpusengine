<corpus-tab-ignored class="corpus-tab-ignored">
    <preloader-spinner if={!corpusListLoaded} center=1></preloader-spinner>
    <div class="tab-content card-content">
        <table if={corpusListLoaded} class="table material-table highlight">
            <thead>
                <tr>
                    <th class="sc-select" style="width: 1px;">
                        <span class="visually-hidden">{_("cp.removeFromIgnored")}</span>
                    </th>
                    <th class="sc-lang">
                        <table-label
                            label={_("language")}
                            desc-allowed={true}
                            asc-allowed={true}
                            order-by="lang"
                            actual-sort={sort.sort}
                            actual-order-by={sort.orderBy}
                            on-sort={onSort}>
                        </table-label>
                    </th>
                    <th>
                        <table-label
                            label={_("name")}
                            desc-allowed={true}
                            asc-allowed={true}
                            order-by="name"
                            actual-sort={sort.sort}
                            actual-order-by={sort.orderBy}
                            on-sort={onSort}>
                        </table-label>
                    </th>
                    <th class="sc-size">
                        <table-label
                            align-right=1
                            label={_("wordP")}
                            desc-allowed={true}
                            asc-allowed={true}
                            order-by="size"
                            actual-sort={sort.sort}
                            actual-order-by={sort.orderBy}
                            on-sort={onSort}>
                        </table-label>
                    </th>
                </tr>
            </thead>
            <tbody if={!visibleCorpora.length}>
                <tr>
                    <td colspan="4">{_("cp.emptyList")}</td>
                </tr>
            </tbody>
            <tbody if={visibleCorpora.length}>
                <tr class="{actual: corpus.corpname == actCorp} row_{idx}"
                        each={corpus, idx in visibleCorpora}
                        if={idx < showLimit }
                        onclick={onRowClick}
                        ref="{idx}_r">
                    <td class="sc-select">
                        <label class="tooltipped" data-tooltip={_("cp.shiftClick")}>
                            <input type="checkbox"
                                    checked={isCorpusChecked(corpus.corpname)}
                                    aria-label={_("cp.removeFromIgnored") + ": " + corpus.name}
                                    onclick={onSelectToggle}>
                            <span></span>
                        </label>
                    </td>
                    <td ref="{idx}_l">{corpus.language_name}</td>
                    <td>
                        <a class="corpusLink"
                                href="#dashboard?corpname={encodeURIComponent(corpus.corpname)}">
                            <span ref="{idx}_n">{corpus.name}</span>
                        </a>
                        <span class="badge new background-color-blue-100 hide-on-small-and-down"
                            data-badge-caption="">
                            {corpus.owner_name}
                        </span>
                    </td>
                    <td class="right-align">
                        {corpus.sizes ? window.Formatter.num(corpus.sizes.wordcount) : ""}
                    </td>
                </tr>
            </tbody>
            <tfoot ref="last">
            </tfoot>
        </table>
        <div if={corpusListLoaded} class="mt-2">
            <button type="button"
                    class="btn btn-secondary"
                    disabled={checkedCount == 0}
                    onclick={onUnignore}>
                {_("cp.removeFromIgnored")}
            </button>
        </div>
    </div>
    <script>
        const {AppStore} = require('core/AppStore.js')
        const {CorpusStore} = require("corpus/CorpusStore.js")
        const {UserDataStore} = require("core/UserDataStore.js")
        const {Auth} = require('core/Auth.js')

        this.store = CorpusStore
        this.data = this.store.data
        this.userid = Auth.getUserId()
        this.sort = {
            sort: 'asc',
            orderBy: 'name'
        }
        this.showLimit = 60
        this.ignoredSet = new Set()
        this.checked = {}
        this.checkedCount = 0
        this.lastCheckedIdx = null

        this.mixin("tooltip-mixin")

        sortCorpora(){
            this.visibleCorpora = this.store.sort(this.visibleCorpora, this.sort)
        }

        refreshIgnored(){
            let ignored = UserDataStore.getGlobalData("ignoredSharedCorpora") || []
            if(!Array.isArray(ignored)){
                ignored = []
            }
            this.ignoredSet = new Set(ignored)
        }

        initData(){
            let corpusList = AppStore.get('corpusListAll') || AppStore.get('corpusList') || []
            let isLoaded = AppStore.get("corpusListLoaded") || corpusList.length > 0
            this.corpusListLoaded = this.corpusListLoaded || isLoaded
            this.allCorpora = corpusList
            this.refreshIgnored()
            if(this.corpusListLoaded){
                this.syncIgnoredWithShared()
            }
            this.allCorpora = this.allCorpora.filter(corpus => {
                return this.ignoredSet.has(corpus.corpname)
            })
            this.visibleCorpora = this.allCorpora
            this.actCorp = AppStore.getActualCorpname()
            this.sortCorpora()
            this.trimChecked()
            this.isMounted && this.update()
        }

        onSort(sort) {
            this.sort = sort
            this.sortCorpora()
            this.update()
        }

        onRowClick(event) {
            if(event.target.closest(".sc-select, a, button, input, label, select, textarea")){
                return
            }
            Dispatcher.trigger("ROUTER_GO_TO", "dashboard", {corpname: event.item.corpus.corpname})
        }

        onSelectToggle(event) {
            event.preventUpdate = true
            let checked = event.target.checked
            let corpname = event.item.corpus.corpname
            if(event.shiftKey && this.lastCheckedIdx !== null){
                this.setCheckedRange(this.lastCheckedIdx, event.item.idx, checked)
            } else {
                if(checked){
                    this.checked[corpname] = true
                } else {
                    delete this.checked[corpname]
                }
                this.checkedCount = Object.keys(this.checked).length
            }
            this.lastCheckedIdx = event.item.idx
            this.update()
        }

        setCheckedRange(startIdx, endIdx, checked){
            let from = Math.min(startIdx, endIdx)
            let to = Math.max(startIdx, endIdx)
            for(let i = from; i <= to; i++){
                let corpus = this.visibleCorpora[i]
                if(!corpus){
                    continue
                }
                if(checked){
                    this.checked[corpus.corpname] = true
                } else {
                    delete this.checked[corpus.corpname]
                }
            }
            this.checkedCount = Object.keys(this.checked).length
        }

        onUnignore(event){
            event.preventUpdate = true
            if(this.checkedCount == 0){
                return
            }
            let selected = Object.keys(this.checked)
            let ignored = Array.from(this.ignoredSet).filter(corpname => {
                return selected.indexOf(corpname) == -1
            })
            UserDataStore.saveGlobalData({ignoredSharedCorpora: ignored})
            UserDataStore.trigger("globalChange")
            AppStore.setIgnoredSharedCorpora(ignored)
            this.checked = {}
            this.checkedCount = 0
            this.initData()
        }

        onCorpusListLoaded() {
            this.initData()
        }

        onUserDataLoaded(){
            this.initData()
        }

        syncIgnoredWithShared(){
            let sharedSet = new Set()
            let corpusList = AppStore.get('corpusListAll') || this.allCorpora
            corpusList.forEach(corpus => {
                if(corpus.owner_id && corpus.owner_id != this.userid){
                    sharedSet.add(corpus.corpname)
                }
            })
            let syncedIgnored = Array.from(this.ignoredSet).filter(corpname => {
                return sharedSet.has(corpname)
            })
            if(syncedIgnored.length != this.ignoredSet.size){
                UserDataStore.saveGlobalData({ignoredSharedCorpora: syncedIgnored})
                UserDataStore.trigger("globalChange")
                AppStore.setIgnoredSharedCorpora(syncedIgnored)
                this.ignoredSet = new Set(syncedIgnored)
            }
        }

        isCorpusChecked(corpname){
            return !!this.checked[corpname]
        }

        trimChecked(){
            let present = new Set(this.allCorpora.map(corpus => corpus.corpname))
            let nextChecked = {}
            let nextCount = 0
            Object.keys(this.checked).forEach(corpname => {
                if(present.has(corpname)){
                    nextChecked[corpname] = true
                    nextCount += 1
                }
            })
            this.checked = nextChecked
            this.checkedCount = nextCount
        }

        isNearEnd(){
            var rect = this.refs.last.getBoundingClientRect();
            return rect.bottom <= ((window.innerHeight || document.documentElement.clientHeight) + 1000) //near end
        }

        onScrollDebounced(){
            if(this.data.tab != "ignored") return
            clearTimeout(this.scrollTimer)
            this.scrollTimer = setTimeout(function(){
                if(this.isNearEnd()){
                    clearTimeout(this.scrollTimer)
                    this.showLimit += 100
                    this.update()
                }
            }.bind(this), 50);
        }

        // first run: before the first render, after every method is defined
        this.initData()

        this.on('mount', () => {
            $(window).on("scroll", this.onScrollDebounced)
            AppStore.on('corpusListChanged', this.onCorpusListLoaded)
            UserDataStore.on("globalChange", this.onUserDataLoaded)
        })

        this.on('unmount', () => {
            $(window).off("scroll", this.onScrollDebounced)
            AppStore.off('corpusListChanged', this.onCorpusListLoaded)
            UserDataStore.off("globalChange", this.onUserDataLoaded)
        })
    </script>
</corpus-tab-ignored>
