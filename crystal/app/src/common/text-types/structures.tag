<structures class="structures text-type">
    <div if={structures.length} class="card {expanded: expanded, collapsed: !expanded}" onclick={onCardClick}>
        <div class="card-content">
            <div class="buttons right">
                <button type="button" class="iconButton btn btn-floating btn-flat tooltipped"
                        data-tooltip={_("structuresHelp")}
                        aria-label={_("structuresHelp")}>
                    <i class="material-icons notranslate grey-text text-darken-1" aria-hidden="true">info_outline</i>
                </button>
            </div>
            <span class="card-title" onclick={onTitleClick}>
                <span class="inline">{_("structures")}</span>
                <i class="material-icons notranslate inline-block vertical-top">{expanded ? "keyboard_arrow_up" : "keyboard_arrow_down"}</i>
            </span>
            <ui-filtering-list if={expanded}
                    ref="list"
                    show-all=1
                    list-size=7
                    deselect-on-click=1
                    options={options}
                    riot-value={value}
                    on-change={onStructureChange}></ui-filtering-list>
        </div>
    </div>

    <script>
        const {AppStore} = require("core/AppStore.js")
        require("./structures.scss")

        this.mixin('tooltip-mixin')
        this.tooltipHtml = true

        const EXCLUDED_STRUCTURES = ["g", "s", "p", "doc"]

        this.expanded = false
        this.value = ""

        updateStructures(){
            this.structures = (AppStore.get("corpus.structures") || []).filter((structure) => {
                return !EXCLUDED_STRUCTURES.includes(structure.name)
            })
            this.options = this.structures.map((structure) => {
                return {
                    value: structure.name,
                    label: structure.label || structure.name
                }
            })
            this._refreshVisibility()
        }

        _refreshVisibility(){
            // the root <structures> element is mounted by the parent flexbox, so an "if"
            // on it never runs - hide it manually so it takes no space when there are no structures
            $(this.root).toggle(!!this.structures.length)
        }

        _refreshValue(){
            let value = this.parent.structureSelection || ""
            if(value !== this.value){
                this.value = value
                this.expanded = this.expanded || !!value
            }
        }

        onCardClick(evt){
            evt.preventUpdate = true
            !this.expanded && this.toggleExpand()
        }

        onTitleClick(evt){
            this.toggleExpand()
            evt.stopPropagation()
        }

        toggleExpand(){
            this.expanded = !this.expanded
            this.update()
        }

        onStructureChange(value){
            this.value = value
            this.parent.setStructureSelection(value)
            // a valid structure selected -> disable all text types; empty value -> enable them
            this.parent.setDisabled(!!value)
        }

        onCorpusChanged(){
            this.updateStructures()
            this.update()
        }

        this.updateStructures()
        this._refreshValue()

        this.on("update", this._refreshValue)

        this.on("mount", () => {
            this._refreshVisibility()
            AppStore.on("corpusChanged", this.onCorpusChanged)
        })

        this.on("unmount", () => {
            AppStore.off("corpusChanged", this.onCorpusChanged)
        })
    </script>
</structures>
