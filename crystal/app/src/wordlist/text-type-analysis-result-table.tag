<text-type-analysis-result-table class="text-type-analysis-result-table">
    <main class="text-type-analysis-result-table" id="maincontent" tabindex="-1">
    <span class="formBlock card-panel inline-block vertical-top">
        <span class="listWrapper">
            <ui-list label-id="textTypeSelect"
                    options={options}
                    classes="headerSelect"
                    name="wlattr"
                    inline={true}
                    riot-value={data.wlattr}
                    on-change={onWlattrChange}
                    help-dialog="tt_select"></ui-list>
        </span>
        <span if={data.raw && data.raw.show_hierarchical_switch}>
            <ui-checkbox ref="hierarchical_top_only"
                    name="hierarchical_top_only"
                    label-id="hierarchical_top_only"
                    checked={data.hierarchical_top_only}
                    on-change={onHierarchicalTopOnlyChange}></ui-checkbox>
        </span>
        <span>
            <ui-select options={wlsortOptions}
                    label-id="show"
                    inline=1
                    name="wlsort"
                    riot-value={data.wlsort}
                    on-change={onWlsortChange}
                    help-dialog="tt_show"></ui-select>
        </span>
        <span>
            <subcorpus-select ref="usesubcorp"
                    riot-value={data.usesubcorp}
                    name="usesubcorp"
                    label={_("subcorpus")}
                    on-change={onSubcorpusChange}></subcorpus-select>
        </span>
        <span>
            <filter-input ref="filter"
                    name="filter"
                    label-id="filterResults"
                    query={query}
                    mode={data.filter}
                    match-case={matchCase}
                    inline=1
                    on-input={onFilterInput}
                    on-change={onFilterChange}
                    on-submit={onFilterSubmit}></filter-input>
            <button type="button"
                    class="btn tooltipped"
                    id="btnSubmitFilter"
                    data-tooltip={capitalize(_("filter"))}
                    onclick={onFilterSubmit}>
                <i class="material-icons notranslate">filter_list</i>
            </button>
            <button type="button"
                    class="btn tooltipped"
                    id="btnCancelFilter"
                    data-tooltip={_("clearFilter")}
                    onclick={onFilterClear}>
                <i class="material-icons notranslate">close</i>
            </button>
        </span>
        <div class="analyzeMultipleTTBtn color-blue-800 mt-12"
                    onclick={onOpenFrequencyClick} role="button" tabindex="0" onkeydown={SkE.activateOnKey}>{_("analyzeMultipleTT")}</div>
    </span>

    <span class="chartBlock inline-block card-panel">
        <span class="left">
            <div class="totalItems m-5"
                    if={data.totalitems}>
                {capitalize(_("wl.items"))}:&nbsp;
                <b>{window.Formatter.num(data.totalitems)}</b>,
                &nbsp;{capitalize(_("totalFrq"))}:
                <b>{window.Formatter.num(data.totalfrq)}</b>
            </div>
        </span>

        <div class="buttons m-4 right-align">
            <span id="btnToggleViewOpts"
                    class="btn btn-floating btn-flat inline-block vertical-top tooltipped"
                    data-tooltip={_("changeViewOpts")}
                    data-position="top">
                <i class="material-icons notranslate"
                        onclick={onChartSettingsClick} role="button" tabindex="0" onkeydown={SkE.activateOnKey} aria-label={_("settings")}>
                    settings
                </i>
            </span>
            <span class="btn btn-floating btn-flat inline-block vertical-top tooltipped"
                    data-tooltip={_("download")}
                    data-position="top">
                <i class="material-icons notranslate" onclick={onChartDownloadClick} role="button" tabindex="0" onkeydown={SkE.activateOnKey} aria-label={_("download")}>
                    cloud_download
                </i>
            </span>
            <div ref="chartSettings"
                    class="mr-4 mt-1 align-right"
                    style="display: none;">
                <ui-slider ref="chartitems"
                        inline=1
                        name="chartitems"
                        label-id="ttsInChart"
                        riot-value={data.chartitems}
                        labels={labels}
                        left-label=1
                        right-label=20
                        disableinput=1
                        min=1
                        max=20
                        on-change={onChartitemsChange}></ui-slider>
            </div>
            <div ref="chartDownloads"
                    class="downloads mt-1 align-right"
                    style="display: none;">
                <button type="button"
                        class="btn btn-flat tooltipped ml-4"
                        onclick={onDownloadTableClick}
                        data-tooltip={_(format + "Warning")}
                        each={format in formats}>
                    <i class="ske-icons skeico_{format}"></i>
                    {format.toUpperCase()}
                </button>
                <button type="button"
                        class="btn btn-flat tooltipped ml-4"
                        onclick={onSvgDownloadClick}
                        data-tooltip={_("svgWarning")}>
                    <i class="material-icons notranslate" aria-hidden="true">code</i>
                    SVG
                </button>
                <button type="button"
                        class="btn btn-flat ml-4 whte-text"
                        onclick={onDownloadChart}>
                    <i class="material-icons notranslate" aria-hidden="true">donut_large</i>
                    {_("chart")}
                </button>
            </div>
        </div>
        <div ref="chart" class="chart"></div>
    </span>

    <div if={data.items.length}
            class="resultBlock oneColumn vertical-top card-panel">
        <column-table ref="table"
                show-line-nums={data.showLineNumbers}
                items={data.showItems}
                col-meta={colMeta}
                start-index={data.showResultsFrom}
                sort={sort}
                order-by={orderBy}
                on-sort={onSort}></column-table>

        <div class="row">
            <div class="inline-block right">
                <ui-pagination
                    if={data.items.length > 10}
                    count={data.items.length}
                    items-per-page={data.itemsPerPage}
                    actual={data.page}
                    on-change={store.changePage.bind(store)}
                    on-items-per-page-change={store.changeItemsPerPage.bind(store)}
                    show-prev-next={true}></ui-pagination>
            </div>
        </div>

        <interfeature-menu ref="interfeatureMenu"
                features={["concordance", "concordanceMacro"]}
                is-Feature-link-active={isFeatureLinkActive}
                get-feature-link-params={getFeatureLinkParams}></interfeature-menu>
    </div>


    <script>
        require("./text-type-analysis-result-table.scss")
        const {AppStore} = require("core/AppStore.js")
        const {Connection} = require("core/Connection.js")
        const {UserDataStore} = require("core/UserDataStore.js")

        this.mixin("feature-child")
        this.mixin("tooltip-mixin")

        if(this.data.filter == "all"){
            this.data.filter = "containing"
        }
        this.data.usesubcorp = UserDataStore.getCorpusData(this.corpus.corpname, "defaultSubcorpus") || this.data.usesubcorp

        this.labels = [5, 10, 15].map(i =>{
            return {
                text: i,
                value: i
            }
        })
        this.query = this.data.keyword
        this.mode = this.data.filter == "all" ? "containing" : this.data.filter
        this.matchCase = !this.data.wlicase
        this.docstructure = AppStore.get("corpus.docstructure")
        this.formats = ["csv", "xlsx", "xml"]
        this.wlsortOptions = [{
            value: "token:l",
            labelId: "tokenCoverage"
        },{
            value: "frq",
            labelId: "structureFrequency",
            disabled: true // #8696gtwzr #8694w13cr
        }]
        this.showSorting = false
        this.sort = "frq"
        this.orderBy = "desc"
        this.totalItems = 0

        updateAttributes(){
            this.options = []
            this.corpus.structures.forEach(struct => {
                if(struct.attributes.length){
                    struct.attributes.forEach(attr => {
                        this.options.push({
                            label: struct.name + " - " + (attr.label || attr.name),
                            value: struct.name + "." + attr.name
                        })
                    }, this)
                }
            }, this)
            this.options.forEach(o => {
                if(AppStore.data.corpus.subcorpattrs.includes(o.value)){
                    o.toTop = true
                }
            })
            this.options.sort((a, b) => {
                if(a.toTop == b.toTop){
                    return a.label.localeCompare(b.label)
                } else if(a.toTop){
                    return -1
                } else{
                    return 1
                }
            })
            this.options.splice(this.options.map(o => o.toTop).lastIndexOf(true), 0, {
                value: "DIVIDER",
                label: "",
                class: "listDivider"
            })

        } 
        this.updateAttributes()
        if(!this.options.find(o => o.value == this.store.data.wlattr)){
            this.store.data.wlattr = AppStore.getFirstWlattr()
        }

        refreshTitle(){
            let attr = this.options.find(o => o.value == this.data.wlattr)
            this.title = attr ? attr.label : ""
        }
        this.refreshTitle()

        onFilterInput(query){
            this.query = query
        }

        onFilterChange(query, mode, matchCase){
            this.query = query
            this.mode = mode
            this.matchCase = matchCase
            this.onFilterSubmit()
        }

        onFilterSubmit(){
            if((this.query != this.data.keyword)
                || (this.query !== ""
                    && (this.mode != this.data.filter
                        || this.matchCase == this.data.wlicase
                        )
                    )
                ){
                this.store.searchAndAddToHistory({
                    keyword: this.query,
                    filter: this.mode,
                    wlicase: !this.matchCase,
                    page: 1
                })
            }
        }

        onFilterClear(){
            this.query = ""
            this.onFilterSubmit()
        }

        onWlattrChange(value){
            this.store.searchAndAddToHistory({
                wlattr: value,
                onecolumn: true,
                page: 1
            })
            this.refreshTitle()
        }

        onSubcorpusChange(value){
            // #8696gtwzr #8694w13cr
            if (value === ""){
                this.wlsortOptions[1].disabled = false
            } else{
                this.wlsortOptions[1].disabled = true
                this.data.wlsort = "token:l"
                this.update()
            }

            this.store.searchAndAddToHistory({
                usesubcorp: value,
                page: 1
            })
        }

        onWlsortChange(wlsort){
            this.store.searchAndAddToHistory({
                wlsort: wlsort,
                page: 1
            })
        }

        onHierarchicalTopOnlyChange(hierarchical_top_only){
            this.store.searchAndAddToHistory({
                hierarchical_top_only: hierarchical_top_only,
                page: 1
            })
        }

        onChartitemsChange(value){
            this.data.chartitems = value
            this.drawChart()
            this.store.updateUrl()
        }

        onChartSettingsClick(evt){
            evt.preventUpdate = true
            $(this.refs.chartDownloads).slideUp()
            $(this.refs.chartSettings).slideToggle()
        }

        onChartDownloadClick(evt){
            evt.preventUpdate = true
            $(this.refs.chartSettings).slideUp()
            $(this.refs.chartDownloads).slideToggle()
        }

        onDownloadTableClick(evt){
            Connection.download(this.store.getDownloadRequest(0), evt.item.format)
        }

        onSvgDownloadClick(evt) {
            window.downloadSVG($("svg", this.refs.chart), "text_type_analysis")
        }

        onOpenFrequencyClick(evt){
            evt.preventUpdate = true
            window.location.href = window.stores.concordance.getUrlToResultPage({
                f_tab: "advanced",
                queryselector: "cql",
                cql: `<${this.docstructure}>`,
                f_freqml: [{attr: this.data.wlattr, "context": "0", base: "kwic"},
                        {attr: AppStore.data.corpus.defaultattr, "context": "0", base: "kwic"}]
            })
            window.stores.concordance.one("onDataLoadAlways", () => {
                Dispatcher.trigger("FEATURE_TOOLBAR_SHOW_OPTIONS", "frequency")
            })
        }

        getFeatureLinkParams(feature, item){
            let options = this.data
            let cql
            let str = window.escapeCharacters(item.str, '"\\')
            if(this.data.wlsort == "token:l"){
                cql = `[] within <${this.data.wlattr.replace(".", " ")}=="${str}"/>`
            } else {
                cql = `<${this.data.wlattr.replace(".", " ")}=="${str}">[]`
            }
            return {
                tab: 'advanced',
                queryselector: "cql",
                default_attr: "word",
                usesubcorp: options.usesubcorp,
                tts: options.tts,
                cql: cql
            }
        }

        setColMeta(){
            let oldValueSorting = this.showSorting    
            this.showSorting = this.data.totalitems <= this.data.wllimit
            this.colMeta = []
            let countLabel = _(this.wlsortOptions.find(w => w.value == this.data.wlsort).labelId)
            this.colMeta = []

            this.colMeta.push({
                id: "str",
                label:  _("wl.attrValue"),
                "class": "_t word",
                word: true,
                sort: {
                    orderBy: "str",
                    descAllowed: this.showSorting,
                    ascAllowed: this.showSorting
                }
            }) 
            this.colMeta.push({
                id: this.data.wlsort,
                class: "frq",
                label: countLabel,
                num: true,
                formatter: window.Formatter.num.bind(Formatter),
                tooltip: "t_id:wl_r_" + this.data.wlsort.split(":")[0],
                sort: {
                    orderBy: "frq",
                    descAllowed: this.showSorting,
                    ascAllowed: this.showSorting
                }
            })
            this.colMeta.push({
                id: "menu",
                "class": "menuColumn col-tab-menu",
                label: "",
                generator: () => {
                    return "<button type=\"button\" class=\"iconButton btn btn-flat btn-floating\"><i class=\"material-icons menuIcon\" >more_horiz</i></button>"
                },
                onclick: function(item, colMeta, evt){
                    this.refs.interfeatureMenu.onOpenMenuButtonClick(evt, item)
                }.bind(this)
            })

            if (this.data.totalitems !== this.totalItems && this.refs.table) {
                this.totalItems = this.data.totalitems
                this.sort = "frq"
                this.orderBy = "desc"
                this.refs.table.update({
                    sort: this.sort,
                    orderBy: this.orderBy
                })
            }

            if (oldValueSorting != this.showSorting && this.refs.table) {
                this.refs.table.update({
                    colMeta: this.colMeta
                })
            }
        }
        this.setColMeta()

        drawChart(node, chartOptions) {
            let attr = this.data.wlsort
            node = node || this.refs.chart
            if(!AppStore.isGoogleChartsLoaded || !node || !this.data.items.length){
                return
            }
            let total = this.data.items.reduce((total, item) => {
                return total += item[attr]
            }, 0)
            let items = this.data.items
            if(items.length > this.data.chartitems){
                items = this.data.items.slice(0, this.data.chartitems)
            }
            let inputData = items.map(item => [item.str, item[attr]])
            inputData.unshift(["", ""])
            let slices = {}
            if(this.data.items.length > this.data.chartitems){
                // other value = total - value of displayed items
                let otherValue = items.reduce((total, item) => {
                    return total -= item[attr]
                }, total)
                if(otherValue){
                    let otherLabel = _("other").toLowerCase()
                    let hasAlreadyOtherValue = !!this.data.items.find(item => item.str.toLowerCase() == otherLabel)
                    if(hasAlreadyOtherValue){
                        otherLabel = _("otherValues")
                    }
                    inputData.push([capitalize(otherLabel), otherValue])
                }
                slices = {
                    [inputData.length - 2]: { // header and index shift
                        color: 'rgb(204, 204, 204)'
                    }
                }
            }
            let data = google.visualization.arrayToDataTable(inputData)

            let options = Object.assign({
                title: this.title,
                pieHole: 0.4,
                backgroundColor: "#fff",
                slices: slices,
                sliceVisibilityThreshold: 0,
                chartArea:{
                    margin: "auto",
                    width: '80%',
                    height: '80%'
                }
            }, chartOptions || {})

            let chart = new google.visualization.PieChart(node)
            chart.draw(data, options)

            this.chartImageUri = chart.getImageURI()
            return chart
        }

        onDownloadChart(){
            if(!this.chartImageUri){
                return
            }
            let a = document.createElement("a")
            a.href = this.chartImageUri
            a.download = "text_type_analysis.png"
            a.click()
        }

        onResizeDebounced(){
            this.timer && clearTimeout(this.timer)
            this.timer = setTimeout(() => {
                clearTimeout(this.timer)
                this.drawChart()
            }, 200)
        }

        onSort(sort){
            if (sort){
                this.orderBy = sort.orderBy
                this.sort = sort.sort
            }
            if (sort.orderBy == 'str') {
                this.data.items.sort((a, b) => (a.str || "").localeCompare(b.str || ""))
            } else if (sort.orderBy == 'frq') {
                let attr = this.data.wlsort
                this.data.items.sort((a, b) => a[attr] - b[attr])
            }
            if (sort.sort == 'desc') {
                this.data.items.reverse()
            }
            this.store.calculatePagination()
            this.update()
        }

        this.on("update", this.updateAttributes)

        this.on("updated", () => {
            this.setColMeta()
            this.drawChart()
        })

        this.on("mount", () => {
            AppStore.loadGoogleCharts()
            AppStore.on("GOOGLE_CHARTS_LOADED", this.drawChart)
            window.addEventListener('resize', this.onResizeDebounced)

            // #8696gtwzr #8694w13cr
            this.wlsortOptions[1].disabled = (this.data.usesubcorp !== "")
            if (this.wlsort === "frq" && this.data.usesubcorp !== ""){
                this.data.wlsort = "token:l"
            }
            this.update()
        })

        this.on("unmount", () => {
            AppStore.off("GOOGLE_CHARTS_LOADED", this.drawChart)
            window.removeEventListener('resize', this.onResizeDebounced)
        })
    </script>
    </main>
</text-type-analysis-result-table>
