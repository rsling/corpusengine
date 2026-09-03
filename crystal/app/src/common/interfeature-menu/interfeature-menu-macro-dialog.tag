<interfeature-menu-macro-dialog class="interfeature-menu-macro-dialog">
    <div each={macro in macros}
            class="doubleLinks pt-1 pb-1">
        <button type="button" 
                class="currentTabLink"
                onclick={onCurrentTabClick}>
            <i class="ske-icons skeico_concordance mr-4 vertical-middle" style="font-size: 24px;"></i>
            {truncate(macro.name, 80)}
        </button>
        <button type="button" 
                class="newTabLink menu-tooltip"
                onclick={onNewTabClick}>
            <i class="material-icons notranslate" aria-hidden="true">open_in_new</i>
            <span class="visually-hidden">{_("openInNewTab")}</span>
        </button>
    </div>

    <script>
        require("./interfeature-menu-macro-dialog.scss")

        const {MacroStore} = require("common/manage-macros/macrostore.js")


        getLink(macro){
            let params = stores.concordance.getFeatureLinkParams(this.opts.params, macro.id)
            return window.stores.concordance.getUrlToResultPage(params)
        }

        this.macros = MacroStore.data.macros.map(macro => {
            return {
                name: macro.name,
                link: this.getLink(macro)
            }
        })

        onCurrentTabClick(evt){
            window.location.href = evt.item.macro.link
        }

        onNewTabClick(evt){
            window.open(evt.item.macro.link, "_blank")
        }
    </script>
</interfeature-menu-macro-dialog>
