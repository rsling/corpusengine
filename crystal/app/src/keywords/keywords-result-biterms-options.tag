<keywords-result-biterms-options>
    <feature-toolbar store={store}
            options={optionsList}
            ref="ftoolbar"
            feature-page="keywords"
            download-disabled={false}
            show-limit={true}
            limit-name={"limit"}
            download-limit={data.keywords_limit}
            formats={["csv", "xlsx", "xml"]}
            hide-on-load={false}
            settings-tag="keywords-tabs">
    </feature-toolbar>

    <script>
        const {Auth} = require("core/Auth.js")
        require('./keywords-tab-biterms.tag')

        this.mixin("feature-child")


        updateAttributes(){
            this.optionsList = [ {
                id: 'view',
                contentTag: 'keywords-result-biterms-view',
                iconClass: 'material-icons',
                icon: 'visibility',
                labelId: 'changeViewOpts'
            }, {
                id: "filter",
                contentTag: 'result-filter',
                disabled: !this.store.hasBeenLoaded || this.data.b_isLoading || !!this.data.b_jobid,
                iconClass: "material-icons",
                icon: "filter_list",
                labelId: 'filterResults'
            }, {
                id: 'info',
                contentTag: 'result-info',
                iconClass: 'material-icons',
                icon: 'info_outline',
                labelId: 'kw.labelInfo',
                contentOpts: {
                    options: [
                        ["b_l2_corpname", _("bt.alignedCorpus")],
                        ["b_wlpat", _("wlpat")],
                        ["b_max_items", _("max_items")],
                        ["alnum", _("kw.alnum")],
                        ["onealpha", _("kw.onealpha")]
                    ],
                    doNotRemove: ["b_l2_corpname"]
                }
            }]
        }
        this.updateAttributes()

        this.on("update", this.updateAttributes)
    </script>
</keywords-result-biterms-options>
