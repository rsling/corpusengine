<corpus-tab-shared class="corpus-tab-shared">
    <preloader-spinner if={!corpusListLoaded} center=1></preloader-spinner>
    <div class="tab-content card-content">
        <div class="controlBar">
            <ui-input
                    class="fuzzy-input"
                    placeholder={_("cp.filterByName")}
                    inline={true}
                    size=15
                    ref="filter"
                    floating-dropdown={true}
                    on-input={onQueryChangeDebounced}
                    suffix-icon={searchQuery !== "" ? "close" : "search"}
                    suffix-icon-label={searchQuery !== "" ? _("cancel") : _("search")}
                    on-suffix-icon-click={onSuffixIconClick}>
            </ui-input>
            <a href="#ca-create" if={window.permissions["ca-create"]}
                    class="btn btn-primary tooltipped btnNewCorpus"
                    data-tooltip={_("ca.newCorpusDesc")} role="button">
                {_("newCorpus")}
            </a>
        </div>
        <table if={corpusListLoaded} class="table material-table highlight">
            <thead>
                <tr>
                    <th class="sc-select" style="width: 1px;">
                        <span class="visually-hidden">{_("cp.addToIgnored")}</span>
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
                    <th style="width: 1px;"><span class="visually-hidden">{_("moreOptions")}</span></th>
                </tr>
            </thead>
            <tbody if={!visibleCorpora.length}>
                <tr>
                    <td colspan="5">{_("cp.emptyList")}</td>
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
                                    aria-label={_("cp.addToIgnored") + ": " + corpus.name}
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
                    <td class="menuCell relative">
                        <button type="button" 
                                if={!config.READ_ONLY}
                                class="iconButton btn btn-flat btn-floating"
                                onclick={onShowCorpMenu} >
                            <i class="material-icons notranslate" aria-hidden="true">more_horiz</i>
                            <span class="visually-hidden">{_("moreOptions")}</span>
                        </button>
                        <button type="button" 
                                if={config.READ_ONLY} 
                                onclick={SkE.showCorpusInfo.bind(this, corpus.corpname)}
                                aria-label={_("corpusInfo")}>
                            <i class="material-icons notranslate" aria-hidden="true">info</i>
                        </button>
                    </td>
                </tr>
            </tbody>
            <tfoot ref="last">
            </tfoot>
        </table>
        <div if={corpusListLoaded} class="mt-2">
            <button type="button"
                    class="btn btn-secondary tooltipped"
                    data-tooltip={_("cp.ignoredTT")}
                    disabled={checkedCount == 0}
                    onclick={onAddToIgnored}>
                {_("cp.addToIgnored")}
            </button>
        </div>
    </div>
    <ul id="sharedCorpMenu" class="dropdown-content horizontalDropdown" role="menu">
        <li each={o in store.corpMenuItems}
                data-item={o.type}
                title={_(o.labelId)}
                role="menuitem">
            <i class="material-icons notranslate" aria-hidden="true">{o.icon}</i>
            <span class="visually-hidden">{_(o.labelId)}</span>
        </li>
    </ul>

    <script>
        const {AppStore} = require('core/AppStore.js')
        const {CorpusStore} = require("corpus/CorpusStore.js")
        const {UserDataStore} = require("core/UserDataStore.js")
        const {Auth} = require('core/Auth.js')
        const FuzzySort = require('libs/fuzzysort/fuzzysort.js')
        require("ca/ca-corpus-download-dialog.tag")

        this.store = CorpusStore
        this.data = this.store.data
        this.userid = Auth.getUserId()
        this.sort = {
            sort: 'asc',
            orderBy: 'name'
        }
        this.showLimit = 60
        this.searchQuery = ""
        this.checked = {}
        this.checkedCount = 0
        this.ignoredCorpora = []
        this.ignoredSet = new Set()
        this.lastCheckedIdx = null

        this.mixin("tooltip-mixin")

        onSuffixIconClick(evt) {
            evt.preventUpdate = true
            this.searchQuery = ""
            this.filterCorpora()
            $(".fuzzy-input input", this.root).focus()
        }

        sortCorpora(){
            this.visibleCorpora = this.store.sort(this.visibleCorpora, this.sort)
        }

        onQueryChangeDebounced(query){
            clearTimeout(this.queryTimer)
            this.queryTimer = setTimeout(function(){
                this.searchQuery = query
                this.showLimit = 60
                this.filterCorpora()
            }.bind(this), 50);
        }

        filterCorpora(query){
            if(this.searchQuery !== ""){
                this.visibleCorpora = []
                let fuzzySorted = FuzzySort.go(this.searchQuery, copy(this.allCorpora), {
                    threshold: -100000,
                    keys: ["language_name", "name"]
                })
                this.visibleCorpora = fuzzySorted.map(fs => {
                    if(fs.score > -Infinity){
                        let c = fs.obj
                        c.score = fs.score
                        c.h_lang = FuzzySort.highlight(fs[0], '<b class="red-text">', "</b>")
                        c.h_corp = FuzzySort.highlight(fs[1], '<b class="red-text">', "</b>")
                        return c
                    }
                }).sort(function(a, b){
                    return Math.sign(b.score - a.score)
                })
            } else{
                this.visibleCorpora = this.allCorpora
                this.sortCorpora()
            }
            this.update()
            this.highlightOccurrences()
        }

        initData(){
            let corpusList = AppStore.get('corpusList') || []
            let isLoaded = AppStore.get("corpusListLoaded") || corpusList.length > 0
            this.corpusListLoaded = this.corpusListLoaded || isLoaded
            this.allCorpora = corpusList
            this.allCorpora = this.allCorpora.filter(corpus => {
                return corpus.owner_id && corpus.owner_id != this.userid
            })
            this.refreshIgnored()
            this.allCorpora = this.allCorpora.filter(corpus => {
                return !this.isIgnoredCorpus(corpus.corpname)
            })
            this.visibleCorpora = this.allCorpora
            this.actCorp = AppStore.getActualCorpname()
            this.sortCorpora()
            this.trimChecked()
            this.isMounted && this.update()
        }

        onShowCorpMenu(event) {
            this.store.showCorpMenu(event, "#sharedCorpMenu")
        }

        onSort(sort) {
            this.sort = sort
            this.sortCorpora()
            this.update()
        }

        onRowClick(event) {
            if(event.target.closest(".sc-select, .menuCell, a, button, input, label, select, textarea, .dropdown-content")){
                return
            }
            this.store.selectCorpus(event.item.corpus)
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

        onAddToIgnored(event){
            event.preventUpdate = true
            if(this.checkedCount == 0){
                return
            }
            let selected = Object.keys(this.checked)
            let ignored = this.ignoredCorpora.slice()
            selected.forEach(corpname => {
                if(ignored.indexOf(corpname) == -1){
                    ignored.push(corpname)
                }
            })
            this.ignoredCorpora = ignored
            this.ignoredSet = new Set(ignored)
            UserDataStore.saveGlobalData({ignoredSharedCorpora: ignored})
            UserDataStore.trigger("globalChange")
            AppStore.setIgnoredSharedCorpora(ignored)
            this.checked = {}
            this.checkedCount = 0
            this.allCorpora = this.allCorpora.filter(corpus => {
                return !this.isIgnoredCorpus(corpus.corpname)
            })
            this.filterCorpora()
        }

        onCorpusListLoaded() {
            this.initData()
        }

        onUserDataLoaded(){
            this.refreshIgnored()
            this.initData()
            this.filterCorpora()
        }

        highlightOccurrences(){
            this.store.highlightOccurrences(this.visibleCorpora, this.refs)
        }

        refreshIgnored(){
            let ignored = UserDataStore.getGlobalData("ignoredSharedCorpora") || []
            if(!Array.isArray(ignored)){
                ignored = []
            }
            this.ignoredCorpora = ignored
            this.ignoredSet = new Set(ignored)
        }

        isIgnoredCorpus(corpname){
            return this.ignoredSet.has(corpname)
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
            if(this.data.tab != "shared") return
            clearTimeout(this.scrollTimer)
            this.scrollTimer = setTimeout(function(){
                if(this.isNearEnd()){
                    clearTimeout(this.scrollTimer)
                    this.showLimit += 100
                    this.update()
                    this.searchQuery !== "" && this.highlightOccurrences()
                }
            }.bind(this), 50);
        } 

        // first run: before the first render, after every method is defined
        this.initData()

        this.on('mount', () => {
            $(window).on("scroll", this.onScrollDebounced)
            AppStore.on('corpusListChanged', this.onCorpusListLoaded)
            UserDataStore.on("globalChange", this.onUserDataLoaded)
            $(".fuzzy-input input", this.root).focus()
        })

        this.on('unmount', () => {
            $(window).off("scroll", this.onScrollDebounced)
            AppStore.off('corpusListChanged', this.onCorpusListLoaded)
            UserDataStore.off("globalChange", this.onUserDataLoaded)
        })
    </script>
</corpus-tab-shared>
