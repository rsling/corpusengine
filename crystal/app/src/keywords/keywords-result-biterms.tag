<biterms-result class="biterms-result">
    <div if={!data.b_isLoading && !data.b_isError && data.b_showItems.length && !data.b_jobid}>
        <div class="resultOptions">
            <result-filter-chip></result-filter-chip>
        </div>
        <column-table ref="table-biterms"
                class="bitermsResults"
                show-line-nums={data.showLineNumbers}
                items={data.b_showItems}
                col-meta={colMeta}
                start-index={data.b_showResultsFrom}
                max-column-count=1>
        </column-table>
        <ui-pagination
                if={data.b_items.length > 10}
                count={data.b_items.length}
                items-per-page={data.b_itemsPerPage}
                actual={data.b_page}
                on-change={store.changePage.bind(store)}
                on-items-per-page-change={store.changeItemsPerPage.bind(store)}
                show-prev-next={true}>
        </ui-pagination>
    </div>
    <result-error
            if={data.b_error && !data.b_isLoading}
            error={data.b_error}
            page="biterms">
    </result-error>
    <div if={!data.b_isLoading && (data.b_isEmpty || data.b_isEmptySearch) && !data.b_isError && !data.b_jobid} class="resultsDataNA">
        {_("kw.emptyResult")}
    </div>
    <bgjob-card if={data.b_jobid}
            is-loading={data.b_isBgJobLoading}
            desc={data.b_raw.desc}
            progress={data.b_raw.processing}
            jobid={data.b_jobid}
            notify={data.b_raw.notifyme}></bgjob-card>
    <div class="center-align pt-32">
        <preloader-spinner if={data.b_isLoading} big={1} show-academic-warning=1></preloader-spinner>
    </div>



<script>
    this.mixin("tooltip-mixin")

    this.store = this.parent.store
    this.data = this.parent.data
    
    setColMeta() {
        this.colMeta = [{
            id: "l1",
            label: _("bt.l1term"),
            word: true,
        }]
        
        if (this.data.showfrq) {
            this.colMeta.push({
                id: "l1freq",
                label: _("bt.l1freq"),
                num: true,
                formatter: window.Formatter.num.bind(Formatter),
                class: "small",
                tooltip: _("bt.freqTooltip", "1")
            })
        }
        
        if (this.data.showkeyness) {
            this.colMeta.push({
                id: "score",
                label: _("bt.score"),
                num: true,
                formatter: value => Formatter.num(value, { maximumFractionDigits: 2 }),
                class: "small",
                tooltip: "t_id:kw_bt_r_keyness"
            })
        }
        
        this.colMeta.push({
            id: "l2",
            labelId: "bt.l2term",
            generator: (item, colMeta) => {
                let ul = ''
                if (item.l2) {
                    ul = '<ul class="cluster">'
                    for (let i=0; i<item.l2.length; i++) {
                        ul += '<li>' + item.l2[i] + '</li>'
                    }
                    ul += '</ul>'
                }
                return ul
            },
            sort: {
                descAllowed: false,
                ascAllowed: false
            },
            tooltip: _("bt.l2termTooltip")
        })
        
        if (this.data.showfrq) {
            this.colMeta.push({
                id: "l2freq",
                labelId: "bt.l2freq",
                generator: (item, colMeta) => {
                    let ul = ''
                    if (item.l2) {
                        ul = '<ul class="cluster">'
                        for (let i=0; i<item.l2.length; i++) {
                            ul += '<li class="small">' + window.Formatter.num(item.l2freq[i]) + '</li>'
                        }
                        ul += '</ul>'
                    }
                    return ul
                },
                tooltip: _("bt.freqTooltip", "2")
            })
            
            this.colMeta.push({
                id: "cofreq",
                labelId: "bt.cofreq",
                generator: (item, colMeta) => {
                    let ul = ''
                    if (item.l2) {
                        ul = '<ul class="cluster">'
                        for (let i=0; i<item.l2.length; i++) {
                            ul += '<li class="small">' + window.Formatter.num(item.cofreq[i]) + '</li>'
                        }
                        ul += '</ul>'
                    }
                    return ul
                },
                tooltip: _("bt.cofreqTooltip")
            })
        }
        
        if (this.data.showlogdice) {
            this.colMeta.push({
                id: "biterm_score",
                label: _("bt.biscore"),
                generator: (item, colMeta) => {
                    let ul = ''
                    if (item.l2) {
                        ul = '<ul class="cluster">'
                        for (let i=0; i<item.l2.length; i++) {
                            ul += '<li class="small">' + window.Formatter.num(item.biterm_score[i]) + '</li>'
                        }
                        ul += '</ul>'
                    }
                    return ul
                },
                tooltip: "t_id:kw_bt_r_logdice"
            })
        }
        
        this.colMeta.push({
            id: 'menu',
            class: 'col-tab-menu',
            menu: 1,
            generator: (item, colMeta) => {
                let ul = ''
                if (item.l2) {
                    ul = '<ul class="cluster">'
                    for (let i=0; i<item.l2.length; i++) {
                        const formValue = {
                            queryselector: 'iquery',
                            keyword: item.l1,
                            lpos: '',
                            wpos: '',
                            default_attr: '',
                            qmcase: false,
                            cql: ''
                        }
                        
                        const formparts = [{
                            corpname: this.store.corpus.corpname,
                            formValue: {
                                queryselector: 'iquery',
                                keyword: item.l2[i],
                                lpos: '',
                                wpos: '',
                                default_attr: '',
                                qmcase: false,
                                cql: '',
                                filter_nonempty: true,
                                pcq_pos_neg: 'pos'
                            }
                        }]
                        
                        const params = this.getFeatureLinkParams('parconcordance', {
                            l1: item.l1,
                            l2: item.l2[i]
                        })
                        
                        const queryParts = [
                            `corpname=${encodeURIComponent(this.store.corpus.corpname)}`,
                            `tab=${params.tab}`,
                            `formValue=${encodeURIComponent(JSON.stringify(params.formValue))}`,
                            `formparts=${encodeURIComponent(JSON.stringify(params.formparts))}`,
                            'showresults=1'
                        ]
                        
                        const queryString = queryParts.join('&')
                        
                        ul += `<li class="small">
                            <a href="#parconcordance?${queryString}" 
                               class="iconButton btn btn-tiny btn-flat btn-floating tooltipped"
                               data-tooltip="${_('kw.bt_r_parconcordance', '2')}"
                               target="_blank"
                               role="button">
                                <i class="material-icons notranslate">open_in_new</i>
                            </a>
                        </li>`
                    }
                    ul += '</ul>'
                }
                return ul
            }
        })
    }
    
    this.setColMeta()

    updateAttributes() {
        this.data = this.parent.data
        this.setColMeta()
    }
    this.updateAttributes()



    getFeatureLinkParams(feature, rowData) {
        let params = {
            tab: 'advanced',
            formparts: [{
                corpname: this.data.b_l2_corpname,
                formValue: {
                    queryselector: 'iquery',
                    keyword: rowData.l2,
                    lpos: '',
                    wpos: '',
                    default_attr: '',
                    qmcase: false,
                    cql: '',
                    filter_nonempty: true,
                    pcq_pos_neg: "pos"
                }
            }],
            formValue: {
                queryselector: 'iquery',
                keyword: rowData.l1,
                lpos: '',
                wpos: '',
                default_attr: '',
                qmcase: false,
                cql: ''
            },
        }
        return params
    }



    this.on("update", this.updateAttributes)
</script>
</biterms-result>