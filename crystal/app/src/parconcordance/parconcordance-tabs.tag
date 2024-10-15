<parconcordance-tab-about>
    <external-text text="parc_about" style="display:block; max-width: 800px;"></external-text>
</parconcordance-tab-about>

<parconcordance-tabs>
    <ui-tabs ref="tabs"
            class="searchTabs"
            tabs={tabs}
            active={data.tab}
            on-tab-change={onTabChange}>
    </ui-tabs>

    <script>
        require('./parconcordance-tab-basic.tag')
        require('./parconcordance-tab-advanced.tag')

        this.mixin('feature-child')

        this.tabs = [{
                tabId: "basic",
                labelId: "basic",
                tag: "parconcordance-tab-basic"
            }, {
                tabId: "advanced",
                labelId: "advanced",
                tag: "parconcordance-tab-advanced"
            }, {
                tabId: "about",
                labelId: "learn",
                tag: "parconcordance-tab-about",
                icon: "school"
            }
        ]

        onTabChange(tabId) {
            this.data.tab = tabId
            if (tabId == "basic") {
                for (let i=0; i<this.data.formparts.length; i++) {
                    this.data.formparts[i].formValue.queryselector = "iquery"
                }
                this.data.formValue.queryselector = "iquery"
            }
            this.store.updateUrl()
            $('.tabContent > .active input[name="keyword"], .tabContent > .active  textarea', this.root).first().focus()
        }
    </script>
</parconcordance-tabs>
