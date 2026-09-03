<ui-tabs class="ui ui-tabs {opts.class}">
    <div>
        <ul ref="tabs"
                class="tabs">
            <li class="tab" each={tab, idx in tabs}>
                <button type="button" 
                    class={button_reset: true, active: tab.tabId == parent.tab}
                    id="tab-link-{tab.tabId}"
                    ref={"link-" + tab.tabId}
                    onclick={onTabClick}>
                    {getLabel(tab)}
                    <i if={tab.icon} class="material-icons" aria-hidden="true">{tab.icon}</i>
                </button>
            </li>
        </ul>
    </div>
    <div class="tabContent">
        <div each={t, idx in tabs}
            ref={"content-" + t.tabId}
            id="tab-{t.tabId}"
            data-is={t.tag}></div>
    </div>

    <script>
        this.mixin('ui-mixin')

        updateAttributes(){
            this.tabs = opts.tabs
            this.tab = isDef(this.opts.active) ? this.opts.active : this.opts.tabs[0].tabId
        }
        this.updateAttributes()

        setTab(tab){
            this.tab = tab
            this.refreshDisplay()
        }

        onTabClick(evt){
            evt.preventUpdate = true
            this.tab = evt.item.tab.tabId
            this.refreshDisplay()
            isFun(this.opts.onTabChange) && this.opts.onTabChange(this.tab)
        }

        refreshDisplay(){
            let allowed = new Set(this.tabs.map(tab => {
                return "tab-" + tab.tabId
            }))
            let activeTabId = this.tab
            if(!activeTabId || this.tabs.findIndex(t => t.tabId == activeTabId) == -1){
                activeTabId = this.tabs.length ? this.tabs[0].tabId : null
            }
            this.tabs.forEach(function(tab){
                let isActive = tab.tabId == activeTabId
                $(this.refs["link-" + tab.tabId]).toggleClass("active", isActive)
            }.bind(this))
            let contentNodes = Array.from(this.root.querySelectorAll(".tabContent > div"))
            let byId = {}
            contentNodes.forEach(node => {
                if(!node.id || !allowed.has(node.id)){
                    node.remove()
                    return
                }
                byId[node.id] = node
            })
            contentNodes.forEach(node => {
                if(node.id && byId[node.id] && byId[node.id] !== node){
                    node.remove()
                }
            })
            Array.from(this.root.querySelectorAll(".tabContent > div")).forEach(node => {
                node.style.display = "none"
                node.classList.remove("active")
            })
            if(activeTabId){
                let activeNode = this.root.querySelector("#tab-" + activeTabId)
                if(activeNode){
                    activeNode.style.display = ""
                    activeNode.classList.add("active")
                }
            }
        }

        onResizeDebounced(){
            this.timer && clearTimeout(this.timer)
            this.timer = setTimeout(() => {
                clearTimeout(this.timer)
                this.fixScrollBar()
            }, 200)
        }

        fixScrollBar(){
            if(this.refs.tabs){
                if(this.refs.tabs.scrollWidth > this.refs.tabs.clientWidth){
                    this.refs.tabs.classList.add("hasScrollbar")
                } else {
                    this.refs.tabs.classList.remove("hasScrollbar")
                }
            }
        }

        this.on("update", this.updateAttributes)
        this.on("updated", this.refreshDisplay)
        this.on("mount", () => {
            this.refreshDisplay()
            window.addEventListener('resize', this.onResizeDebounced)
            delay(this.fixScrollBar, 500) // if tab is in modal we need to wait for animation
        })

        this.on("unmount", () => {
            window.removeEventListener('resize', this.onResizeDebounced)
        })
    </script>
</ui-tabs>
