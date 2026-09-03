<keywords-tab-biterms class="keywords-tab-biterms">
    <button type="button" 
            if={store.data.alignedCorpora.length}
            onclick={onResetClick.bind(this, 'biterms')}
            data-tooltip={_("kw.resetOptionsTip")}
            class="tooltipped tabFormResetBtn btn btn-floating btn-flat" aria-label={_("kw.resetOptionsTip")}>
        <i class="material-icons notranslate text-darken-1 grey-text">settings_backup_restore</i>
    </button>
    <div class="card-content">
        <div if={store.data.alignedCorpora.length}>
            <div class="row">
                <div class="fixedWidthForm">
                    <div class="row mb-8">
                        <div class="col s12 m6">
                            <ui-filtering-list
                                    ref="b_l2_corpname"
                                    options={store.data.alignedCorpora}
                                    name="b_l2_corpname"
                                    label-id="bt.alignedCorpus"
                                    close-on-select={true}
                                    value-in-search={true}
                                    open-on-focus={true}
                                    on-change={onAlignedCorpusChange}
                                    floating-dropdown={true}
                                    riot-value={options.b_l2_corpname}>
                            </ui-filtering-list>
                        </div>
                    </div>
                    <div class="row mb-8">
                        <div class="col l6 m6 s12 bDivider">
                            <ui-input
                                    validate=1
                                    name="b_max_items"
                                    label-id="maxItems"
                                    on-change={onOptionChange}
                                    size=7
                                    type="number"
                                    min="0"
                                    max={data.keywords_limit}
                                    tooltip="t_id:kw_a_max_keywords"
                                    riot-value={options.b_max_items}>
                            </ui-input>  
                            <br>
                            <ui-checkbox name="onealpha"
                                    label-id="kw.onealpha"
                                    class="bCheckbox"
                                    on-change={onOptionChange}
                                    tooltip="t_id:kw_a_onealpha"
                                    checked={options.onealpha}>
                            </ui-checkbox>
                            <br>
                            <ui-checkbox name="alnum"
                                    label-id="kw.alnum"
                                    class="bCheckbox"
                                    on-change={onOptionChange}
                                    tooltip="t_id:kw_a_alnum"
                                    checked={options.alnum}>
                            </ui-checkbox>
                            <br>   
                            <ui-checkbox name="exclude"
                                    label-id="wl.excludeWords"
                                    class="bExclude"
                                    checked={options.exclude}
                                    tooltip="t_id:kw_a_exclude"
                                    on-change={onExcludeWordsClicked}>
                            </ui-checkbox>
                            <div class="pl-5">
                                <expandable-textarea if={options.exclude}
                                        ref="wlblacklist"
                                        required="required"
                                        validate="1"
                                        name="wlblacklist"
                                        value={typeof options.wlblacklist === "string" ?
                                                options.wlblacklist :
                                                options.wlblacklist.join("\n")}
                                        rows="1"
                                        label-id={options.exclude ? "ng.pasteListHere" : ""}
                                        on-change={onOptionChange}
                                        dialog-title={_("wl.excludeWords")}
                                        style="max-width: 250px;">
                                </expandable-textarea>
                            </div>                             
                        </div>
                        <div class="col l6 m6 s12">
                            <ui-input name="b_wlpat"
                                    label-id="matchingRegexL1"
                                    on-change={onOptionChange}
                                    type="text"
                                    tooltip="t_id:kw_wlpat"
                                    riot-value={options.b_wlpat}>
                            </ui-input>
                            <br>
                            <ui-input name="b_wlpat2"
                                    label-id="matchingRegexL2"
                                    on-change={onOptionChange}
                                    type="text"
                                    tooltip="t_id:kw_wlpat"
                                    riot-value={options.b_wlpat2}>
                            </ui-input>
                        </div>
                    </div>
                </div>
            </div>  
        </div>
        
        <div if={store.data.alignedCorpora.length} class="primaryButtons searchBtn">
            <button type="button" 
                    id="btnGoAdv"
                    class="btn btn-primary"
                    disabled={!options.b_l2_corpname}
                    onclick={onBitermsSearch}>{_("go")}</button>
        </div>
        <div if={!store.data.alignedCorpora.length}>
            {_("bt.noAlignedCorpora")}
        </div>
    </div>
    <script>
        this.mixin("feature-child")
        const {AppStore} = require("core/AppStore.js")
        const {Auth} = require('core/Auth.js')

        updateAttributes(){
            this.options = {};
            ["b_l2_corpname", "onealpha", "alnum", "b_max_items", "b_wlpat", "b_wlpat2", "wlblacklist", "exclude"].forEach(name => {
                this.options[name] = this.store.data[name]
            })
            if (!this.options.b_l2_corpname || !this.store.data.alignedCorpora.some(item => item.value === this.options.b_l2_corpname)) {
                this.options.b_l2_corpname = this.store.data.alignedCorpora.length && this.store.data.alignedCorpora[0].value
            }
        }      
        this.updateAttributes()

        onResetClick() {       
            this.store.resetGivenOptions(this.options)
            this.options.b_l2_corpname = this.store.data.alignedCorpora.length && this.store.data.alignedCorpora[0].value
            this.store.updateUrl()
            this.update()
        }

        onExcludeWordsClicked(checked) {
            this.onOptionChange(checked, 'exclude')
            if(!checked){
                this.options.wlblacklist = ""
            }
            checked && $("textarea[name=\"wlblacklist\"]").focus()
        }

        onOptionChange(value, name) {
            this.options[name] = value
            this.store.updateUrl()
            this.update()
        }

        onAlignedCorpusChange(value){
            this.options.b_l2_corpname = value
            this.store.updateUrl()
            this.update()
        }

        _refreshAlignedCorpora(){
            this.options.b_l2_corpname = this.store.data.alignedCorpora.length && this.store.data.alignedCorpora[0].value
            this.update()
        }

        onBitermsSearch(){
            this.store.resetSearchAndAddToHistory(Object.assign(this.options, {ref_corpname: this.store.data.ref_corpname}))
            Dispatcher.trigger("FEATURE_TOOLBAR_SHOW_OPTIONS", null)
        }

        this.on("mount", () => {
            AppStore.on("corpusChanged", this._refreshAlignedCorpora)
        })

        this.on("unmount", () => {
            AppStore.off("corpusChanged", this._refreshAlignedCorpora)
        })

    </script>
</keywords-tab-biterms>