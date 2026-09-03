<dynamic-container>
    <div>
        <div each={item in opts.items}>
            <span onclick={removeItem} role="button" tabindex="0" onkeydown={SkE.activateOnKey}>remove</span>
            <div data-is={tagType} data={item}>
            </div>
        </div>

        <span onclick={addItem} role="button" tabindex="0" onkeydown={SkE.activateOnKey} aria-label={_("add")}>
            <i class="material-icons notranslate">add</i>
        </span>
    </div>

    <script>

        this.tagType = opts.tagType // cannot use opts.tagType directly in template

        removeItem(evt){
            let item = evt.item.id
            this.opts.onItemRemove(item)
        }

        addItem(item){
            this.opts.onItemAdd()
            this.update()
        }
    </script>
</dynamic-container>